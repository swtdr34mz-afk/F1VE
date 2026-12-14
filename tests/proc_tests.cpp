/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (F1VE) */
/* The processor as a host drives it (not only the engine): the saved state out and back in, a program index that
 * no longer exists, a program found by its name, the sequence as numbers and as old bytes, a program change while
 * the sequencer runs (also from another thread, as a host's message thread does).
 *   Fake5ProcTests   (exit code 0: all passed) */
#include "PluginProcessor.h"
#include <atomic>
#include <cstdio>
#include <thread>

static int fails = 0;
#define CHECK(c, what)                                                                                              \
    do {                                                                                                             \
        if (!(c)) {                                                                                                  \
            std::printf("FAIL %s (line %d)\n", what, __LINE__);                                                     \
            fails++;                                                                                                 \
        }                                                                                                            \
    } while (0)

static std::unique_ptr<juce::XmlElement> stateXml(Fake5Processor &p)
{
    juce::MemoryBlock mb;
    p.getStateInformation(mb);
    return juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int)mb.getSize());
}
static void setXml(Fake5Processor &p, const juce::XmlElement &x)
{
    juce::MemoryBlock mb;
    juce::AudioProcessor::copyXmlToBinary(x, mb);
    p.setStateInformation(mb.getData(), (int)mb.getSize());
}
static bool runBlocks(Fake5Processor &p, int blocks, bool notes)
{
    juce::AudioBuffer<float> buf(2, 256);
    for (int b = 0; b < blocks; b++) {
        juce::MidiBuffer m;
        if (notes && b % 8 == 0)
            m.addEvent(juce::MidiMessage::noteOn(1, 48 + b % 12, (juce::uint8)100), 3);
        if (notes && b % 8 == 4)
            m.addEvent(juce::MidiMessage::noteOff(1, 48 + (b - 4) % 12), 3);
        buf.clear();
        p.processBlock(buf, m);
        for (int c = 0; c < 2; c++)
            for (int i = 0; i < 256; i++)
                if (!std::isfinite(buf.getSample(c, i)))
                    return false;
    }
    return true;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    using namespace f5;

    /* 1. round trip: program, an edited knob, the sequence */
    {
        Fake5Processor a;
        const int last = a.programCount() - 1;   /* (a fresh install: only a few programs) */
        a.setCurrentProgram(last);
        a.setValue(P_CUTOFF, 77);
        auto x = stateXml(a);
        Fake5Processor b;
        setXml(b, *x);
        CHECK(b.getCurrentProgram() == last, "round trip: program");
        CHECK(b.value(P_CUTOFF) == 77, "round trip: edited knob");
        CHECK(b.programName() == a.programName(), "round trip: name");
    }

    /* 2. an index past the end (a user program on another computer): clamped, COMPARE does not read outside */
    {
        Fake5Processor a;
        auto x = stateXml(a);
        x->setAttribute("program", 9999);
        x->removeAttribute("programName");
        Fake5Processor b;
        setXml(b, *x);
        CHECK(b.getCurrentProgram() >= 0 && b.getCurrentProgram() < b.programCount(), "index clamped");
        b.setCompare(true);
        b.setCompare(false);
        CHECK(true, "compare survived");
    }

    /* 3. found by name: the list changed, the index points elsewhere, the name is the one */
    {
        Fake5Processor a;
        auto x = stateXml(a);
        x->setAttribute("program", 0);
        const int last = a.programCount() - 1;
        x->setAttribute("programName", a.getProgramName(last));
        Fake5Processor b;
        setXml(b, *x);
        CHECK(last == 0 || b.getCurrentProgram() == last, "program found by name");
    }

    /* 4. the sequence: as numbers (version 2), and an old project with only the bytes (version 1) */
    {
        Fake5Processor a;
        auto x = stateXml(a);
        auto *pg = x->getChildByName("FAKE5PROGRAM");
        CHECK(pg != nullptr && pg->getIntAttribute("version") == 2 && pg->hasAttribute("steps"), "version 2 written");
        if (pg != nullptr) {
            /* a file from a build with fewer steps: 4 steps of 2 notes, length 3 */
            pg->setAttribute("steps", "4 2 3 | 62 100 0 0 64 90 0 0 66 80 0 0 0 0 0 0");
            pg->removeAttribute("seq");
            Fake5Processor b;
            setXml(b, *x);
            auto s = b.seqCopy();
            CHECK(s.length == 3 && s.note[0][0] == 62 && s.vel[1][0] == 90 && s.note[2][0] == 66, "steps read as numbers");

            /* version 1: only the bytes */
            SeqData old = s;
            old.note[0][0] = 70;
            juce::MemoryBlock mb(&old, sizeof old);
            pg->setAttribute("version", 1);
            pg->removeAttribute("steps");
            pg->setAttribute("seq", mb.toBase64Encoding());
            Fake5Processor c;
            setXml(c, *x);
            CHECK(c.seqCopy().note[0][0] == 70, "version 1 bytes still read");
        }
    }

    /* 5. a program change while the sequencer runs: the parameters are the new program's after the next block,
          and nothing goes NaN; then the same from a second thread while blocks run */
    {
        Fake5Processor p;
        p.setPlayConfigDetails(0, 2, 48000.0, 256);
        p.prepareToPlay(48000.0, 256);
        p.setValue(P_SEQ_PLAY, 1);
        CHECK(runBlocks(p, 40, true), "playing: finite");
        p.setCurrentProgram(p.programCount() - 1);
        CHECK(runBlocks(p, 2, false), "after change: finite");
        CHECK(p.value(P_SEQ_PLAY) == 0, "a new program waits for PLAY");
        CHECK(!p.edited(), "the parameters are the new program's");

        std::atomic<bool> stop{false};
        std::thread host([&] {
            int k = 0;
            while (!stop.load()) {
                p.setCurrentProgram(k++ % juce::jmin(20, p.programCount()));
            }
        });
        bool fin = runBlocks(p, 400, true);
        stop = true;
        host.join();
        CHECK(fin, "changes from another thread: finite");
        p.releaseResources();
    }

    std::printf(fails ? "%d FAILED\n" : "processor tests: all passed\n", fails);
    return fails ? 1 : 0;
}
