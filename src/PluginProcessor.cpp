/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FAKE5) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include <algorithm>
#include <cmath>
#include "PanelDialog.h"
#include "Welcome.h"
#include "WindowSize.h"
#include "PluginEditor.h"
#include "SyxImport.h"
#include "BinaryData.h"
#include "SwtdFolder.h"

using namespace f5;

/* ------------------------------------------------------------------------------- parameters --- */
juce::AudioProcessorValueTreeState::ParameterLayout Fake5Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < NPARAM; p++) {
        const ParamDef &d = PARAMS[p];
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{d.id, 1}, d.name, d.lo, d.hi, d.def,
            juce::AudioParameterIntAttributes().withStringFromValueFunction([p](int v, int) {
                char t[32];
                paramText(p, v, t, sizeof t);
                return juce::String(t);
            })));
    }
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"voices", 1}, "Voices",
                                                            juce::StringArray{"5 Voices", "10 Voices"}, 0));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"host_sync", 1}, "Host Sync", true));
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"quality", 1}, "Quality",
                                                            juce::StringArray{"ECO (2x)", "HIGH (4x)"}, 1));
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"transpose", 1}, "Transpose", -2, 2, 0));
    /* the Take 5's FOOT FUNCTION (OS 2.0): the sustain pedal holds notes, or starts and stops the sequencer */
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"foot_func", 1}, "Foot Function",
                                                            juce::StringArray{"Sustain", "Seq Start/Stop"}, 0));
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"master_coarse", 1}, "Master Coarse", -12, 12, 0));
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"master_fine", 1}, "Master Fine", -50, 50, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"volume", 1}, "Volume", juce::NormalisableRange<float>(0.0f, 1.0f), 0.7f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return v <= 0.0001f ? juce::String("-inf") : juce::String(20.0f * std::log10(v * v * 2.0f), 1) + " dB";
        })));
    return layout;
}

Fake5Processor::Fake5Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "FAKE5", createLayout())
{
    for (int p = 0; p < NPARAM; p++)
        params[p] = apvts.getParameter(PARAMS[p].id);
    keepLegacyBank();
    loadUserPrograms();
    live = FACTORY[0];
    applyProgram(FACTORY[0], true);
    setupRemote();
    setupHardware();
}

/* the hardware link: the Take 5's description (swtd-hw/synths/, shared with 0MN1), its bytes to FAKE5's sound and
 * back (dsp/SyxImport), and what FOLLOW sends that a dump does not hold */
void Fake5Processor::setupHardware()
{
    juce::String err;
    hw.setProfile(swtd::hw::Profile::fromJson(juce::String::fromUTF8(BinaryData::sequentialtake5_json, BinaryData::sequentialtake5_jsonSize), err));
    jassert(hw.profile() != nullptr);
    hw.hooks.load = [this](const swtd::hw::Dump &d) {
        Program p;
        if (take5FromRaw(d.raw, p))
            loadSound(p);
    };
    hw.hooks.current = [this](const swtd::hw::Dump *base, std::vector<uint8_t> &raw) {
        raw = take5ToRaw(currentProgram(), base ? &base->raw : nullptr);
        return true;
    };
    hw.hooks.extras = [this](std::vector<std::pair<int, int>> &x) {
        x = {{41, value(P_E1_DEL)}, {48, value(P_E2_DEL)}, {59, value(P_UNI_KEYMODE)}, {60, value(P_UNI_RETRIG)},
             {168, value(P_ARP_RELATCH)}, {169, value(P_SPLIT_1)}, {171, value(P_SPLIT_2)}};
    };
}

void Fake5Processor::loadSound(const Program &p)
{
    compare = false;
    applyProgram(p, true);
    setProgramName(juce::String(p.name));
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

/* the phone remote: filter, envelopes, effects, arp / seq / unison / glide, HOLD, PANIC and the programs (< >) */
void Fake5Processor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (auto [id, label] : {std::pair{"cutoff", "Cutoff"}, {"reso", "Resonance"}, {"e1_amt", "Env Amount"}, {"drive", "Drive"},
                             {"keyamt", "Key Amount"}, {"overdrive", "Overdrive"}})
        remote.addParam(id, label, "FILTER");
    for (auto [id, label] : {std::pair{"e1_att", "F Attack"}, {"e1_dec", "F Decay"}, {"e1_sus", "F Sustain"}, {"e1_rel", "F Release"},
                             {"e2_att", "A Attack"}, {"e2_dec", "A Decay"}, {"e2_sus", "A Sustain"}, {"e2_rel", "A Release"}})
        remote.addParam(id, label, "ENVELOPES");
    for (auto [id, label] : {std::pair{"fx_mix", "FX Mix"}, {"fx_misc", "FX Fback"}, {"rev_mix", "Reverb"}, {"rev_decay", "Rev Decay"},
                             {"vintage", "Vintage"}, {"pgm_vol", "Volume"}})
        remote.addParam(id, label, "FX");
    remote.addParam("arp_on", "Arp", "PERFORM", K::toggle);
    remote.addParam("seq_play", "Seq", "PERFORM", K::toggle);
    remote.addParam("unison", "Unison", "PERFORM", K::toggle);
    remote.addParam("glide", "Glide", "PERFORM", K::toggle);
    remote.addParam("uni_detune", "Detune", "PERFORM");
    remote.addParam("glide_rate", "Glide Rate", "PERFORM");
    remote.addAction("hold", "Hold", "PERFORM", [this] { command(C_HOLD, holdNow.load() ? 0 : 1); }, K::pad);
    remote.setLitGetter("hold", [this] { return holdNow.load(); });
    remote.addAction("panic", "Panic", "PERFORM", [this] { command(C_PANIC); }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = programCount();
                              if (n > 0)
                                  setCurrentProgram((juce::jlimit(0, n - 1, getCurrentProgram()) + d + n) % n);
                          },
                          [this] { return programName(); });
    remote.start();
}


int Fake5Processor::value(int p) const { return (int)std::lround(params[p]->convertFrom0to1(params[p]->getValue())); }
void Fake5Processor::setValue(int p, int v)
{
    auto *q = params[p];
    v = juce::jlimit(PARAMS[p].lo, PARAMS[p].hi, v);
    swtd::gestureBegin(q);
    q->setValueNotifyingHost(q->convertTo0to1((float)v));
    swtd::gestureEnd(q);
}

void Fake5Processor::command(Cmd c, int v)
{
    int s1, n1, s2, n2;
    fifo.prepareToWrite(1, s1, n1, s2, n2);
    if (n1 > 0)
        cmds[(size_t)s1] = {(int)c, v};
    else if (n2 > 0)
        cmds[(size_t)s2] = {(int)c, v};
    fifo.finishedWrite(n1 + n2);
}

/* ------------------------------------------------------------------------------- programs --- */
void Fake5Processor::applyProgram(const Program &p0, bool toHost)
{
    Program p = p0;
    p.p[P_SEQ_PLAY] = 0;                       /* (a new program: the sequencer waits for PLAY) */
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        pending = p;
        live = p;
    }
    /* the parameters first, the flag last: a block in between must not take the new program with the old values */
    if (toHost)
        for (int i = 0; i < NPARAM; i++)
            params[i]->setValueNotifyingHost(params[i]->convertTo0to1((float)p.p[i]));
    pendingSet.store(true);
}

const Program &Fake5Processor::storedProgram() const
{
    return program < NFACTORY ? FACTORY[program] : userPrograms[(size_t)(program - NFACTORY)];
}

void Fake5Processor::setCurrentProgram(int index)
{
    if (index < 0 || index >= programCount())
        return;
    program = index;
    compare = false;
    applyProgram(storedProgram(), true);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String Fake5Processor::getProgramName(int index)
{
    if (index >= 0 && index < NFACTORY)
        return juce::String(FACTORY[index].name);
    if (index >= NFACTORY && index < programCount())
        return juce::String(userPrograms[(size_t)(index - NFACTORY)].name);
    return {};
}

juce::String Fake5Processor::programName() const
{
    char n[NAME_LEN];
    {
        juce::SpinLock::ScopedLockType lock(progLock);   /* (only the copy under the lock, the String after it) */
        std::memcpy(n, live.name, sizeof n);
    }
    n[NAME_LEN - 1] = 0;
    return juce::String(n);
}
void Fake5Processor::setProgramName(const juce::String &n)
{
    juce::SpinLock::ScopedLockType lock(progLock);
    std::snprintf(live.name, NAME_LEN, "%s", n.substring(0, NAME_LEN - 1).toRawUTF8());
}
SeqData Fake5Processor::seqCopy() const
{
    juce::SpinLock::ScopedLockType lock(progLock);
    return live.seq;
}
int Fake5Processor::chordNotes() const
{
    juce::SpinLock::ScopedLockType lock(progLock);
    return chordCount(live);
}

Program Fake5Processor::currentProgram() const
{
    Program p;
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        p = live;
    }
    for (int i = 0; i < NPARAM; i++)
        p.p[i] = (int16_t)value(i);
    p.p[P_SEQ_PLAY] = 0;
    return p;
}

bool Fake5Processor::edited() const
{
    if (program < 0 || program >= f5::NFACTORY + (int)userPrograms.size())
        return false;
    const Program &s = storedProgram();
    for (int i = 0; i < NPARAM; i++)
        if (i != P_SEQ_PLAY && value(i) != s.p[i])
            return true;
    return false;
}

void Fake5Processor::setCompare(bool on)
{
    if (on == compare)
        return;
    if (on) {
        editKept = currentProgram();
        compare = true;
        applyProgram(storedProgram(), true);
    } else {
        compare = false;
        applyProgram(editKept, true);
    }
}

juce::File Fake5Processor::programFolder()
{
    /* until 1.6 the plugin was called FAKE5: its folder (programs, hardware library) comes along once */
    auto now = swtd::folder::of("F1VE"), old = swtd::folder::of("FAKE5");
    if (!now.isDirectory() && old.isDirectory())
        old.copyDirectoryTo(now);
    return now.getChildFile("Programs");
}

void Fake5Processor::programToXml(const Program &p, juce::XmlElement &x)
{
    x.setAttribute("name", juce::String(p.name));
    x.setAttribute("version", 2);   /* 2: the sequence also as numbers ("steps"), not only as raw bytes */
    for (int i = 0; i < NPARAM; i++)
        x.setAttribute(PARAMS[i].id, (int)p.p[i]);
    juce::MemoryBlock mb(&p.seq, sizeof p.seq);
    x.setAttribute("seq", mb.toBase64Encoding());
    juce::MemoryBlock cb(p.chord, sizeof p.chord);
    x.setAttribute("chord", cb.toBase64Encoding());
    /* the same as plain numbers, independent of the struct's layout: "steps notes length | note vel ..." */
    juce::String t;
    t << SEQ_STEPS << ' ' << SEQ_NOTES << ' ' << (int)p.seq.length << " |";
    for (int st = 0; st < SEQ_STEPS; st++)
        for (int k = 0; k < SEQ_NOTES; k++)
            t << ' ' << (int)p.seq.note[st][k] << ' ' << (int)p.seq.vel[st][k];
    x.setAttribute("steps", t);
    juce::String ch;
    for (int k = 0; k < CHORD_N; k++)
        ch << (k ? " " : "") << (int)p.chord[k];
    x.setAttribute("chordNotes", ch);
}

bool Fake5Processor::programFromXml(const juce::XmlElement &x, Program &p)
{
    programInit(p);
    std::snprintf(p.name, NAME_LEN, "%s", x.getStringAttribute("name", "Program").substring(0, NAME_LEN - 1).toRawUTF8());
    for (int i = 0; i < NPARAM; i++)
        p.p[i] = (int16_t)juce::jlimit(PARAMS[i].lo, PARAMS[i].hi, x.getIntAttribute(PARAMS[i].id, PARAMS[i].def));
    if (!x.hasAttribute(PARAMS[P_NOISE_COLOR].id))
        p.p[P_NOISE_COLOR] = NC_PINK_WHITE;      /* (a program from before NOISE COLOUR: its noise as it was) */
    const int version = x.getIntAttribute("version", 1);   /* (newer than this build: what it knows is read) */
    if (version >= 2 && x.hasAttribute("steps")) {
        /* the numbers: a file with fewer or more steps / notes per step keeps what fits */
        auto t = juce::StringArray::fromTokens(x.getStringAttribute("steps"), " ", "");
        t.removeEmptyStrings();
        const int fs = t[0].getIntValue(), fn = t[1].getIntValue();
        if (fs > 0 && fn > 0 && t.size() >= 4 + 2 * fs * fn) {
            p.seq.length = (uint8_t)juce::jlimit(0, SEQ_STEPS, t[2].getIntValue());
            for (int st = 0; st < juce::jmin(fs, SEQ_STEPS); st++)
                for (int k = 0; k < juce::jmin(fn, SEQ_NOTES); k++) {
                    const int at = 4 + 2 * (st * fn + k);
                    p.seq.note[st][k] = (uint8_t)juce::jlimit(0, 255, t[at].getIntValue());
                    p.seq.vel[st][k] = (uint8_t)juce::jlimit(0, 127, t[at + 1].getIntValue());
                }
        }
        auto c = juce::StringArray::fromTokens(x.getStringAttribute("chordNotes"), " ", "");
        c.removeEmptyStrings();
        for (int k = 0; k < CHORD_N; k++)
            p.chord[k] = (int8_t)(k < c.size() ? juce::jlimit(-1, 127, c[k].getIntValue()) : -1);
    } else {
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding(x.getStringAttribute("seq")) && mb.getSize() == sizeof p.seq)
            std::memcpy(&p.seq, mb.getData(), sizeof p.seq);
        juce::MemoryBlock cb;
        if (cb.fromBase64Encoding(x.getStringAttribute("chord")) && cb.getSize() == sizeof p.chord)
            std::memcpy(p.chord, cb.getData(), sizeof p.chord);
    }
    if (p.seq.length > SEQ_STEPS)
        p.seq.length = SEQ_STEPS;
    return true;
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had F1VE before keeps the old bank,
 * written once as their own programs into Programs/Legacy (new players start without it). Their own programs are
 * never touched. */
void Fake5Processor::keepLegacyBank()
{
    bool usedBefore = winsize::file("FAKE5").existsAsFile() || swtd::folder::of("F1VE").isDirectory()
                      || swtd::folder::of("FAKE5").isDirectory();
    if (!welcome::firstRun("FAKE5", usedBefore))
        return;
    auto folder = programFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    for (int i = 0; i < NLEGACY; i++) {
        juce::XmlElement x("FAKE5PROGRAM");
        programToXml(LEGACY[i], x);
        auto name = juce::File::createLegalFileName(juce::String(LEGACY[i].name));
        auto f = folder.getChildFile(juce::String(i + 1).paddedLeft('0', 3) + " " + name + ".fake5");
        if (!f.existsAsFile())
            x.writeTo(f);
    }
}

void Fake5Processor::loadUserPrograms()
{
    userPrograms.clear();
    userFiles.clear();
    userCategories.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    for (auto &e : swtd::presets::scan(programFolder(), "*.fake5", {"FAKE5"}))
        if (auto &f = e.file; auto xml = juce::XmlDocument::parse(f))
            if (xml->hasTagName("FAKE5PROGRAM")) {
                Program p;
                if (programFromXml(*xml, p)) {
                    userPrograms.push_back(p);
                    userFiles.push_back(f);
                    userCategories.push_back(e.category);
                }
            }
}

int Fake5Processor::writeProgram(const juce::String &name)
{
    auto clean = name.trim().substring(0, NAME_LEN - 1);
    if (clean.isEmpty())
        return -1;
    Program p = currentProgram();
    std::snprintf(p.name, NAME_LEN, "%s", clean.toRawUTF8());
    juce::XmlElement xml("FAKE5PROGRAM");
    programToXml(p, xml);
    auto folder = programFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".fake5")))
        return -1;
    setProgramName(clean);
    loadUserPrograms();
    for (size_t i = 0; i < userPrograms.size(); i++)
        if (juce::String(userPrograms[i].name) == clean) {
            program = NFACTORY + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ------------------------------------------------------------------------------- the block --- */
bool Fake5Processor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Fake5Processor::prepareToPlay(double sampleRate, int)
{
    glide.prepare(sampleRate, params);
    uiMidi.reset(sampleRate);
    engine.prepare(sampleRate);
    Program cur = currentProgram();             /* (it takes the lock itself: not inside it) */
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        pending = cur;
    }
    pendingSet.store(true);
    clearHeld();
    sentVoices = -1;
    lastGain = -1.0f;
}

void Fake5Processor::clearHeld()
{
    for (bool &h : held)
        h = false;
    nHeld = 0;
    for (int &c : mpeHeld)                      /* (a lost note-off must not switch MPE on later) */
        c = 0;
}

void Fake5Processor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, mpeOn && m.getChannel() >= 2))
        return;
    const int ch = m.getChannel();
    /* MPE switches itself on: the controller's MPE message (RPN 6 on channel 1), or notes held on two member
       channels (2..16) at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeOn = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeOn = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    engine.setMpe(mpeOn.load());
    if (m.isNoteOn()) {
        int n = juce::jlimit(0, 127, m.getNoteNumber() + 12 * transpose);
        if (!held[n]) {
            held[n] = true;
            nHeld++;
        }
        engine.noteChannel(ch);
        engine.noteOn(n, m.getFloatVelocity());
        engine.noteChannel(0);
    } else if (m.isNoteOff()) {
        int n = juce::jlimit(0, 127, m.getNoteNumber() + 12 * transpose);
        if (held[n]) {
            held[n] = false;
            nHeld--;
        }
        engine.noteOff(n);
    } else if (m.isPitchWheel())
        engine.mpeBend(ch, (float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure())
        engine.mpePressure(ch, (float)m.getChannelPressureValue() / 127.0f);
    else if (m.isAftertouch())
        engine.pressure((float)m.getAfterTouchValue() / 127.0f);
    else if (m.isSustainPedalOn() || m.isSustainPedalOff()) {
        if (apvts.getRawParameterValue("foot_func")->load() > 0.5f) {
            if (m.isSustainPedalOn() && !footDown) {         /* (a press: PLAY on or off, as the panel's button) */
                auto *q = params[P_SEQ_PLAY];
                q->setValueNotifyingHost(q->getValue() > 0.5f ? 0.0f : 1.0f);
            }
            footDown = m.isSustainPedalOn();
        } else
            engine.sustain(m.isSustainPedalOn());
    }
    else if (m.isController()) {
        int cc = m.getControllerNumber();
        float v = (float)m.getControllerValue() / 127.0f;
        if (cc == 74 && mpeOn.load() && ch >= 2) { engine.mpeSlide(ch, mpeSlide.map(v)); return; }   /* (MPE slide: that note's) */
        switch (cc) {
        case 1: engine.modWheel(v); break;
        case 2: engine.breath(v); break;
        case 4: engine.foot(v); break;
        case 11: engine.expression(v); break;
        case 120: engine.panic(); clearHeld(); break;
        case 123: engine.allOff(); clearHeld(); break;
        case 121:
            engine.bend(0.0f);
            engine.modWheel(0.0f);
            engine.pressure(0.0f);
            engine.sustain(false);
            break;
        default: break;
        }
    } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
        engine.allOff();
        clearHeld();
    }
}

void Fake5Processor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);

    /* a whole program (a program change, a project): its sequence and chord, then the parameters below */
    if (pendingSet.exchange(false)) {
        Program p;
        bool got = false;
        {
            juce::SpinLock::ScopedTryLockType lock(progLock);   /* (never wait for the message thread here) */
            if (lock.isLocked()) {
                p = pending;
                got = true;
            }
        }
        if (got) {
            engine.setProgram(p);
            for (int i = 0; i < NPARAM; i++) {
                sent[i] = p.p[i];
                glide.to(i, (float)p.p[i], true);      /* (a whole program: no gliding) */
            }
        } else
            pendingSet.store(true);                              /* busy: the next block */
    }
    /* the parameters, when they change */
    for (int i = 0; i < NPARAM; i++) {
        int v = (int)std::lround(params[i]->convertFrom0to1(params[i]->getValue()));
        if (v != sent[i]) {
            if (i == P_SEQ_PLAY)
                engine.seqPlay(v != 0);
            if (!glide.to(i, (float)v))
                engine.setParam(i, (float)v);
            sent[i] = (int16_t)v;
        }
    }
    glide.settle([&](int i, float v) { engine.setParam(i, v); });
    int voices = apvts.getRawParameterValue("voices")->load() > 0.5f ? 10 : 5;
    if (voices != sentVoices) {
        engine.setVoices(voices);
        sentVoices = voices;
    }
    transpose = (int)std::lround(apvts.getRawParameterValue("transpose")->load());
    engine.setQuality(apvts.getRawParameterValue("quality")->load() > 0.5f ? 1 : 0);
    engine.setTune((int)std::lround(apvts.getRawParameterValue("master_coarse")->load()),
                   (int)std::lround(apvts.getRawParameterValue("master_fine")->load()));

    /* the panel's commands */
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead(fifo.getNumReady(), s1, n1, s2, n2);
        auto run = [&](const Command &c) {
            switch (c.c) {
            case C_RECORD: engine.seqRecord(c.v != 0); break;
            case C_REST: engine.seqRest(); break;
            case C_TIE: engine.seqTie(); break;
            case C_BACK: engine.seqBack(); break;
            case C_HOLD: engine.hold(c.v != 0); break;
            case C_CHORD: engine.storeChord(); break;
            case C_PANIC: engine.panic(); clearHeld(); break;
            default: break;
            }
        };
        for (int i = 0; i < n1; i++)
            run(cmds[(size_t)(s1 + i)]);
        for (int i = 0; i < n2; i++)
            run(cmds[(size_t)(s2 + i)]);
        fifo.finishedRead(n1 + n2);
    }

    /* the host's tempo and position */
    bool sync = apvts.getRawParameterValue("host_sync")->load() > 0.5f;
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm())
                bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition())
                ppq = *q;
        }
    engine.host(playing, ppq, bpm, sync);

    uiMidi.removeNextBlockOfMessages(midi, n);
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

    int done = 0;
    auto render = [&](int from, int len) {
        glide.render(len, [&](int i, float v) { engine.setParam(i, v); },
                     [&](int at, int k) { engine.render(L + from + at, R + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > done) {
            render(done, at - done);
            done = at;
        }
        handleMidi(meta.getMessage());
    }
    if (n > done)
        render(done, n - done);

    /* for the editor: the scope (mono), from the newest rising zero crossing that leaves SCOPE_N samples after it */
    {
        float peak = 0.0f;
        for (int i = 0; i < n; i++) {
            float s = 0.5f * (L[i] + R[i]);
            scopeRing[scopeW] = s;
            scopeW = (scopeW + 1) & 2047;
            peak = std::max(peak, std::fabs(s));
        }
        int start = (scopeW - SCOPE_N - 1) & 2047;
        for (int back = 0; back < 2048 - SCOPE_N - 2; back++) {
            int i = (scopeW - SCOPE_N - 1 - back) & 2047;
            if (scopeRing[i] <= 0.0f && scopeRing[(i + 1) & 2047] > 0.0f) { start = (i + 1) & 2047; break; }
        }
        for (int i = 0; i < SCOPE_N; i++)
            scope[i].store(scopeRing[(start + i) & 2047], std::memory_order_relaxed);
        scopeLevel.store(peak, std::memory_order_relaxed);
        scopeSeq.fetch_add(1, std::memory_order_relaxed);
    }
    for (int v = 0; v < MAXV; v++)
        voiceLevel[v].store(engine.voiceLevel(v), std::memory_order_relaxed);
    seqStepNow.store(engine.seqStep(), std::memory_order_relaxed);
    recStepNow.store(engine.seqRecStep(), std::memory_order_relaxed);
    seqTransNow.store(engine.seqTransposition(), std::memory_order_relaxed);
    recording.store(engine.seqRecording(), std::memory_order_relaxed);
    beatLed.store(engine.clockBeat(), std::memory_order_relaxed);
    lfoNow[0].store(engine.lfoValue(0), std::memory_order_relaxed);
    lfoNow[1].store(engine.lfoValue(1), std::memory_order_relaxed);
    bpmNow.store(engine.bpmNow(), std::memory_order_relaxed);
    holdNow.store(engine.holding(), std::memory_order_relaxed);
    keysHeld.store(nHeld, std::memory_order_relaxed);
    /* what the engine changed itself: the sequence, the chord */
    {
        const Program &ep = engine.program();
        juce::SpinLock::ScopedTryLockType lock(progLock);
        if (lock.isLocked() && !pendingSet.load()) {
            std::memcpy(&live.seq, &ep.seq, sizeof live.seq);
            std::memcpy(live.chord, ep.chord, sizeof live.chord);
        }
    }

    float vol = apvts.getRawParameterValue("volume")->load();
    float gain = vol * vol * 2.0f;
    if (lastGain < 0.0f)
        lastGain = gain;
    buffer.applyGainRamp(0, 0, n, lastGain, gain);
    if (buffer.getNumChannels() > 1)
        buffer.applyGainRamp(1, 0, n, lastGain, gain);
    lastGain = gain;
    meter.store(juce::jmax(buffer.getMagnitude(0, 0, n), meter.load() * 0.8f), std::memory_order_relaxed);
    for (int c = 2; c < buffer.getNumChannels(); c++)
        buffer.clear(c, 0, n);
}

/* ------------------------------------------------------------------------------ state --- */
void Fake5Processor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    state.setProperty("program", program, nullptr);
    state.setProperty("programName", getProgramName(program), nullptr);   /* (found by name if the list changed) */
    state.setProperty("stateVersion", 2, nullptr);
    state.setProperty("uiScale", (double)uiScale.load(), nullptr);
    state.setProperty("uiScaleSet", uiScaleSet.load(), nullptr);
    state.setProperty("mpe", mpeOn.load(), nullptr);
    mpeSlide.save(state);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    auto *pg = xml->createNewChildElement("FAKE5PROGRAM");
    programToXml(currentProgram(), *pg);
    copyXmlToBinary(*xml, destData);
}

void Fake5Processor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType()))
        return;
    Program p;
    bool hasProg = false;
    if (auto *pg = xml->getChildByName("FAKE5PROGRAM")) {
        hasProg = programFromXml(*pg, p);
        xml->removeChildElement(pg, true);
    }
    auto state = juce::ValueTree::fromXml(*xml);
    program = juce::jlimit(0, juce::jmax(0, programCount() - 1), (int)state.getProperty("program", 0));
    if (state.hasProperty("programName")) {   /* (stateVersion 2: a preset added or removed keeps the right one) */
        const auto want = state.getProperty("programName").toString();
        if (getProgramName(program) != want)
            for (int i = 0; i < programCount(); i++)
                if (getProgramName(i) == want) {
                    program = i;
                    break;
                }
    }
    state.removeProperty("programName", nullptr);
    state.removeProperty("stateVersion", nullptr);
    uiScale = (float)(double)state.getProperty("uiScale", 0.9);
    uiScaleSet = (bool)state.getProperty("uiScaleSet", false);
    mpeOn = (bool)state.getProperty("mpe", false);
    mpeSlide.load(state);
    midiLearn.load(state, *this);
    apvts.replaceState(state);
    if (hasProg) {
        /* the parameters came with the state; the sequence, chord and name with the program */
        for (int i = 0; i < NPARAM; i++)
            p.p[i] = (int16_t)value(i);
        applyProgram(p, false);
    }
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<swtdkeep::Face> r0;
    juce::SharedResourcePointer<f5ui::UiResources> r1;
};

} // namespace

juce::AudioProcessorEditor *Fake5Processor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new Fake5Editor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Fake5Processor(); }
