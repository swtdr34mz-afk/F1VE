/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FAKE5) */
/* FAKE5's engine tests, without JUCE: every factory program at 44.1, 48 and 96 kHz (no NaN, no runaway, sound where
 * there should be, silence after), every effect type and the reverb at their extremes, the filter singing, any buffer
 * size the same, unison and chord memory, the arp, the sequencer (recording, rests, ties, transpose), LOW SPLIT, the
 * three ENV ROUTINGs, FM, 5 and 10 voices, the CPU. A failure exits non-zero. */
#include "Engine.h"
#include "Presets.h"
#include "stereo_check.h"
#include "SyxImport.h"
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace f5;
static int fails = 0;
#define CHECK(c, ...)                                                                                                   \
    do {                                                                                                                \
        if (!(c)) {                                                                                                     \
            std::printf("FAIL: " __VA_ARGS__);                                                                          \
            std::printf("\n");                                                                                          \
            fails++;                                                                                                    \
        }                                                                                                               \
    } while (0)

struct Stats {
    float peak = 0, rms = 0;
    bool nan = false;
};
static Stats run(Engine &e, int frames, int block = 256)
{
    std::vector<float> L(block), R(block);
    Stats s;
    double sum = 0;
    int done = 0;
    while (done < frames) {
        int n = std::min(block, frames - done);
        e.render(L.data(), R.data(), n);
        for (int i = 0; i < n; i++) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i]))
                s.nan = true;
            s.peak = std::max(s.peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
            sum += L[i] * L[i] + R[i] * R[i];
        }
        done += n;
    }
    s.rms = (float)std::sqrt(sum / (2.0 * frames));
    return s;
}

static void chord(Engine &e, bool on)
{
    const int notes[4] = {48, 55, 60, 64};
    for (int n : notes)
        on ? e.noteOn(n, 0.8f) : e.noteOff(n);
}

int main(int argc, char **argv)
{
    /* UNISON, played fast and overlapping: one strike per key pressed, none when a key is let go
       (it used to strike again on each key let go: fast lines got extra notes trailing behind) */
    {
        static Engine u;
        u.prepare(48000.0);
        u.panic();
        Program pu = FACTORY[0];
        pu.p[P_UNISON] = 1;
        pu.p[P_UNI_RETRIG] = 1;
        u.setProgram(pu);
        u.setVoices(10);
        const long s0 = u.voiceStarts(0);
        const int line[6] = {48, 50, 52, 53, 55, 57};
        for (int i = 0; i < 6; i++) {
            u.noteOn(line[i], 0.8f);
            run(u, 2400, 48);
            if (i > 0)
                u.noteOff(line[i - 1]);          /* (legato: the last key let go after the next one) */
            run(u, 2400, 48);
        }
        u.noteOff(line[5]);
        run(u, 24000, 48);
        const long strikes = u.voiceStarts(0) - s0;
        CHECK(strikes <= 6, "unison played fast: %ld strikes for 6 keys", strikes);
    }

    /* the programs: the factory's, and any Take 5 .syx files named (LOAD SYX's reading, on its owner's sounds) */
    std::vector<Program> progs(FACTORY, FACTORY + NFACTORY);
    for (int a = 1; a < argc; a++) {
        std::ifstream f(argv[a], std::ios::binary);
        std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto im = importTake5Syx(b.data(), b.size());
        std::printf("%s: %d programs\n", argv[a], (int)im.size());
        CHECK(!im.empty(), "%s: no programs", argv[a]);
        progs.insert(progs.end(), im.begin(), im.end());
    }
    /* SAVE SYX: every program out as a Take 5 edit buffer dump and back in through LOAD SYX: the same sound (but for
       what the Take 5 keeps coarser: the noise in steps of 2, a synced effect time, a reverb mix under 3 when on) */
    {
        int diffs = 0;
        for (int i = 0; i < NFACTORY; i++) {
            auto b = exportTake5Syx(FACTORY[i]);
            CHECK(b.size() == 4698 && b[0] == 0xF0 && b[3] == 0x03 && b.back() == 0xF7, "%s: SAVE SYX's message", FACTORY[i].name);
            for (size_t k = 1; k + 1 < b.size(); k++)
                CHECK(b[k] < 0x80, "%s: a data byte over 127", FACTORY[i].name);
            auto back = importTake5Syx(b.data(), b.size());
            CHECK(back.size() == 1, "%s: SAVE SYX not read back", FACTORY[i].name);
            if (back.size() != 1)
                continue;
            CHECK(std::strcmp(back[0].name, FACTORY[i].name) == 0, "%s: name came back as %s", FACTORY[i].name, back[0].name);
            for (int k = 0; k < NPARAM; k++)
                if (back[0].p[k] != FACTORY[i].p[k] && k != P_NOISE && k != P_FX_TIME && k != P_REV_MIX && k < P_NOISE_COLOR &&
                    !(k == P_O2_PITCH && FACTORY[i].p[k] > PARAMS[k].hi))
                    diffs++;
        }
        CHECK(diffs == 0, "SAVE SYX: %d values did not come back", diffs);   /* (the OS 2.2 values: not in a dump F1VE knows) */
    }
    const int NP = (int)progs.size();
    const Program *PR = progs.data();
    std::printf("%d factory programs, %d in all\n", NFACTORY, NP);
    /* the factory: the INIT PATCH and three SIGNATURE sounds (a poly, a pad, a bass); the old bank kept as LEGACY */
    CHECK(NFACTORY == 4 && std::strcmp(FACTORY[0].name, "Init Patch") == 0, "factory: %d programs, first %s", NFACTORY, FACTORY[0].name);
    for (int i = 1; i < NFACTORY; i++)
        CHECK(std::strncmp(FACTORY[i].name, "SIG ", 4) == 0, "factory %d not a SIGNATURE sound: %s", i, FACTORY[i].name);
    CHECK(NLEGACY > 16, "legacy bank: only %d programs", NLEGACY);
    /* every program, three rates */
    const double rates[3] = {44100.0, 48000.0, 96000.0};
    for (double sr : rates)
        for (int p = 0; p < NP; p++) {
            Engine e;
            e.prepare(sr);
            e.setProgram(PR[p]);
            e.host(false, 0.0, 120.0, false);
            if (PR[p].seq.length)
                e.seqPlay(true);
            chord(e, true);
            Stats a = run(e, (int)(sr * 2.0));
            chord(e, false);
            e.seqPlay(false);
            Stats b = run(e, (int)(sr * 1.0));
            CHECK(!a.nan && !b.nan, "%s @%g: NaN", PR[p].name, sr);
            /* (a Take 5's own program may be meant quiet, or for the mod wheel: only FAKE5's must sound) */
            CHECK(a.peak < (p < NFACTORY ? 2.5f : 4.0f), "%s @%g: peak %.2f", PR[p].name, sr, a.peak);
            CHECK(p >= NFACTORY || a.rms > 0.01f, "%s @%g: too quiet (rms %.4f)", PR[p].name, sr, a.rms);
            if (sr == 44100.0)
                std::printf("  %2d %-18s peak %.2f rms %.3f\n", p, PR[p].name, a.peak, a.rms);
        }
    /* every effect, the reverb and the overdrive at the top, resonance at the top */
    for (int fx = 0; fx < NFXTYPE; fx++)
        for (int sync = 0; sync < 2; sync++) {
            Engine e;
            e.prepare(48000.0);
            Program p;
            programInit(p);
            p.p[P_FX_ON] = 1;
            p.p[P_FX_TYPE] = (int16_t)fx;
            p.p[P_FX_SYNC] = (int16_t)sync;
            p.p[P_FX_TIME] = 127;
            p.p[P_FX_MIX] = 127;
            p.p[P_FX_MISC] = 127;
            p.p[P_REV_ON] = 1;
            p.p[P_REV_MIX] = 127;
            p.p[P_REV_DECAY] = 127;
            p.p[P_RESO] = 127;
            p.p[P_CUTOFF] = 500;
            p.p[P_OVERDRIVE] = 127;
            p.p[P_DRIVE] = 127;
            e.setProgram(p);
            chord(e, true);
            Stats a = run(e, 48000 * 2);
            chord(e, false);
            Stats b = run(e, 48000 * 4);
            CHECK(!a.nan && !b.nan, "fx %s: NaN", FXTYPE_NAME[fx]);
            CHECK(a.peak < 8.0f && b.peak < 8.0f, "fx %s: peak %.2f / %.2f", FXTYPE_NAME[fx], a.peak, b.peak);
        }
    /* the reverb: a tail that falls, and at DECAY 0 is short */
    {
        Engine e;
        e.prepare(48000.0);
        Program p;
        programInit(p);
        p.p[P_REV_ON] = 1;
        p.p[P_REV_MIX] = 90;
        p.p[P_REV_DECAY] = 70;
        p.p[P_E2_REL] = 0;
        e.setProgram(p);
        e.noteOn(60, 1.0f);
        run(e, 4800);
        e.noteOff(60);
        Stats t1 = run(e, 48000), t2 = run(e, 48000), t3 = run(e, 48000 * 8);
        std::printf("  plate tail: %.4f, %.4f, then %.6f\n", t1.rms, t2.rms, t3.rms);
        CHECK(t1.rms > 0.005f && t2.rms < t1.rms && t3.rms < 0.03f * t1.rms, "the plate's tail does not fall");
    }
    /* the 4-pole sings at full resonance with nothing in */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.p[P_O1_LEVEL] = 0;
        p.p[P_RESO] = 127;
        p.p[P_CUTOFF] = 600;
        p.p[P_KEYAMT] = 127;
        e.setProgram(p);
        e.noteOn(60, 1.0f);
        Stats a = run(e, 44100 * 2);
        std::printf("  self-oscillation: peak %.2f rms %.3f\n", a.peak, a.rms);
        CHECK(a.rms < 0.02f, "the filter runs away on its own at full resonance (rms %.4f): the Take 5's does not (DEEP SCAN 17.12.2026)", a.rms);
    }
    /* FM: louder in the upper partials than without; never NaN at the top of the index, sync with it */
    {
        Engine e;
        e.prepare(48000.0);
        Program p;
        programInit(p);
        p.p[P_O1_SHAPE] = 0;
        p.p[P_O2_SHAPE] = 0;
        p.p[P_FM] = 1;
        p.p[P_O2_LEVEL] = 127;
        p.p[P_SYNC] = 1;
        p.p[P_O2_OCT] = 2;
        e.setProgram(p);
        for (int n = 24; n < 120; n += 12)
            e.noteOn(n, 1.0f);
        Stats a = run(e, 48000 * 2);
        CHECK(!a.nan && a.peak < 3.0f && a.rms > 0.01f, "FM at the top: rms %.3f peak %.2f", a.rms, a.peak);
    }
    /* any buffer size: the same samples */
    {
        Engine a, b;
        a.prepare(44100.0);
        b.prepare(44100.0);
        a.setProgram(LEGACY[3]);
        b.setProgram(LEGACY[3]);
        chord(a, true);
        chord(b, true);
        std::vector<float> L1(44100), R1(44100), L2(44100), R2(44100);
        a.render(L1.data(), R1.data(), 44100);
        int done = 0, sizes[5] = {1, 7, 64, 333, 1000}, k = 0;
        while (done < 44100) {
            int n = std::min(sizes[k++ % 5], 44100 - done);
            b.render(L2.data() + done, R2.data() + done, n);
            done += n;
        }
        float diff = 0;
        for (int i = 0; i < 44100; i++)
            diff = std::max(diff, std::fabs(L1[i] - L2[i]));
        CHECK(diff < 1e-6f, "the buffer size changes the sound (%.3g)", diff);
    }
    /* unison of all ten, chord memory, 5 voices */
    {
        Engine e;
        e.prepare(44100.0);
        e.setVoices(10);
        Program p;
        programInit(p);
        p.p[P_UNISON] = 1;
        p.p[P_UNI_VOICES] = 10;
        p.p[P_UNI_DETUNE] = 7;
        e.setProgram(p);
        e.noteOn(40, 1.0f);
        Stats a = run(e, 44100);
        CHECK(e.voicesSounding() == 10, "unison 10: %d voices", e.voicesSounding());
        CHECK(!a.nan && a.peak < 3.0f, "unison: peak %.2f", a.peak);
        e.setVoices(5);
        run(e, 4410);
        CHECK(e.voicesSounding() <= 5, "5 voices: %d sound", e.voicesSounding());
        e.noteOff(40);
        run(e, 44100);
        /* CHORD MEMORY: a chord held, UNISON: one key plays it */
        e.setVoices(5);
        for (int n : {48, 52, 55})
            e.noteOn(n, 1.0f);
        e.storeChord();
        for (int n : {48, 52, 55})
            e.noteOff(n);
        run(e, 44100);
        CHECK(chordCount(e.program()) == 3, "chord memory: %d notes", chordCount(e.program()));
        e.noteOn(60, 1.0f);
        run(e, 4410);
        CHECK(e.voicesSounding() == 3, "chord memory plays %d voices", e.voicesSounding());
        e.noteOff(60);
        run(e, 44100);
    }
    /* polyphony: 5 voices take a sixth note from the oldest, 10 play ten */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        e.setProgram(p);
        for (int n = 0; n < 6; n++)
            e.noteOn(48 + n * 3, 0.9f);
        run(e, 4410);
        CHECK(e.voicesSounding() == 5, "5 voices: %d sound", e.voicesSounding());
        e.allOff();
        run(e, 44100);
        e.setVoices(10);
        for (int n = 0; n < 10; n++)
            e.noteOn(40 + n * 3, 0.9f);
        run(e, 4410);
        CHECK(e.voicesSounding() == 10, "10 voices: %d sound", e.voicesSounding());
    }
    /* the three ENV ROUTINGs */
    for (int r = 0; r < NENVROUTING; r++) {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.p[P_ENV_ROUTING] = (int16_t)r;
        p.p[P_E1_DEST] = MD_OSC1_FINE;
        p.p[P_E1_AMT] = 40;
        p.p[P_E2_AMT] = 60;
        p.p[P_CUTOFF] = 400;
        e.setProgram(p);
        chord(e, true);
        Stats a = run(e, 44100);
        chord(e, false);
        run(e, 44100 * 2);
        CHECK(a.rms > 0.01f && !a.nan, "routing %d: rms %.4f", r, a.rms);
        CHECK(e.voicesSounding() == 0, "routing %d: %d voices after", r, e.voicesSounding());
    }
    /* LOW SPLIT: under the split point an octave down (its release found again) */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.p[P_SPLIT_1] = 1;
        p.p[P_SPLIT_POINT] = 60;
        e.setProgram(p);
        e.noteOn(50, 1.0f);
        run(e, 4410);
        e.setParam(P_SPLIT_POINT, 40);           /* (moved while the key is held) */
        e.noteOff(50);
        run(e, 44100);
        CHECK(e.voicesSounding() == 0, "low split: the note hangs");
    }
    /* the arp, and with unison */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.p[P_ARP_ON] = 1;
        p.p[P_ARP_OCT] = 2;
        p.p[P_ARP_MODE] = AM_UPDOWN;
        p.p[P_ARP_REPEAT] = 1;
        p.p[P_E2_REL] = 5;
        e.setProgram(p);
        e.host(false, 0.0, 120.0, false);
        chord(e, true);
        Stats a = run(e, 44100 * 2);
        CHECK(a.rms > 0.005f && !a.nan, "arp: rms %.4f", a.rms);
        chord(e, false);
        run(e, 44100);
        CHECK(e.voicesSounding() == 0, "arp: %d voices after", e.voicesSounding());
        p.p[P_UNISON] = 1;
        p.p[P_UNI_VOICES] = 4;
        e.setProgram(p);
        chord(e, true);
        Stats u = run(e, 44100);
        CHECK(!u.nan && u.rms > 0.005f && u.peak < 3.0f, "arp + unison: rms %.4f peak %.2f", u.rms, u.peak);
        chord(e, false);
        run(e, 44100);
    }
    /* the sequencer: plays, ties, stops; records with rests and ties; transposes */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.p[P_E2_REL] = 5;
        p.seq.length = 4;
        for (int s = 0; s < 4; s++) {
            p.seq.note[s][0] = (uint8_t)(48 + s * 3 + 2);
            p.seq.vel[s][0] = 100;
        }
        p.seq.note[2][0] = PN_TIE;
        e.setProgram(p);
        e.host(false, 0.0, 120.0, false);
        e.seqPlay(true);
        Stats a = run(e, 44100 * 2);
        CHECK(a.rms > 0.005f, "seq: rms %.4f", a.rms);
        e.seqRecord(true);                       /* (while it plays: RECORD and a key transpose) */
        e.noteOn(65, 1.0f);
        e.noteOff(65);
        e.seqRecord(false);
        CHECK(e.seqTransposition() == 5, "seq transpose %d", e.seqTransposition());
        run(e, 44100);
        e.seqPlay(false);
        run(e, 44100);
        CHECK(e.voicesSounding() == 0, "seq: %d voices after stop", e.voicesSounding());
        e.seqRecord(true);
        e.noteOn(60, 0.9f);
        e.noteOn(64, 0.9f);
        e.noteOff(60);
        e.noteOff(64);
        e.seqRest();
        e.noteOn(67, 0.9f);
        e.noteOff(67);
        e.seqTie();
        e.seqRecord(false);
        const SeqData &s = e.seqData();
        CHECK(s.length == 4, "recorded length %d", s.length);
        CHECK(s.note[0][0] == 62 && s.note[0][1] == 66 && s.note[1][0] == PN_REST && s.note[2][0] == 69 && s.note[3][0] == PN_TIE,
              "recorded notes");
    }
    /* every modulation source to every destination: nothing breaks */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.p[P_REV_ON] = 1;
        p.p[P_FX_ON] = 1;
        for (int s = 1; s < NMODSRC; s++) {
            for (int k = 0; k < NMOD; k++) {
                int d = 1 + (s * NMOD + k) % (NMODDST - 1);
                p.p[P_MOD1 + k * MOD_N + MOD_SRC] = (int16_t)s;
                p.p[P_MOD1 + k * MOD_N + MOD_AMT] = (int16_t)((k & 1) ? 127 : -127);
                p.p[P_MOD1 + k * MOD_N + MOD_DST] = (int16_t)d;
            }
            e.setProgram(p);
            e.modWheel(1.0f);
            e.pressure(0.7f);
            chord(e, true);
            Stats a = run(e, 22050);
            chord(e, false);
            Stats b = run(e, 22050);
            CHECK(!a.nan && !b.nan && a.peak < 8.0f, "mod source %s: peak %.2f", MODSRC_NAME[s], a.peak);
        }
    }
    /* the CPU: 10 voices, both effects, 10 s of audio */
    {
        Engine e;
        e.prepare(48000.0);
        e.setVoices(10);
        Program p = LEGACY[11];
        e.setProgram(p);
        for (int n = 0; n < 10; n++)
            e.noteOn(40 + n * 4, 0.9f);
        for (int q = 1; q >= 0; q--) {
            e.setQuality(q);
            auto t0 = std::chrono::steady_clock::now();
            run(e, 48000 * 10);
            double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::printf("  CPU: 10 voices + effects, %s: %.1f %% of one core\n", q ? "HIGH" : "ECO", s * 10.0);
        }
    }
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        for (int k : {P_E1_SUS, P_E1_REL, P_E2_SUS, P_E2_REL}) p.p[k] = (int16_t)PARAMS[k].hi;
        e.setProgram(p);
        run(e, 4410);
        e.noteOn(60, 0.8f);
        run(e, 22050);
        e.noteOff(60);
        run(e, 44100);                                   /* one second after the key */
        Stats a = run(e, 4410);
        std::printf("  release max: rms %.4f a second after the key\n", a.rms);
        CHECK(a.rms > 0.001, "amp RELEASE at max: silent a second after the key (%.5f)", a.rms);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        Engine e;
        e.prepare(48000.0);
        std::vector<float> bl(256), br(256);
        auto go = [&](int n) { for (int d = 0; d < n; d += 256) e.render(bl.data(), br.data(), std::min(256, n - d)); };
        const int N = NFACTORY;
        for (int k = 0; k < N; k++) {
            e.panic(); go(256);
            e.setProgram(FACTORY[k]);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(4800);
            e.setProgram(FACTORY[(k + 1) % N]);
            go(2400);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 20);
            int a = e.voicesSounding();
            e.panic(); go(256);
            e.setProgram(FACTORY[(k + 1) % N]);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(7200);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 20);
            int b = e.voicesSounding();
            CHECK(a <= b, "patch %d -> %d while keys are held: %d voices still sound (%d without the change)", k, (k + 1) % N, a, b);
        }
    }
#define PSET(p, k, v) (p).p[k] = (int16_t)(v)
#define ESET(e, k, v) (e).setParam(k, v)

    /* crackle and NaN check (as pluginval does): every parameter at random, programs and automation; a NaN fails */
    {
        uint32_t seed = 0x1234567u;
        auto rnd = [&seed](int lo, int hi) { seed = seed * 1664525u + 1013904223u; return lo + (int)((seed >> 8) % (uint32_t)(hi - lo + 1)); };
        int nanAt = -1;
        std::vector<float> L(64), R(64);
        for (int it = 0; it < 120; it++) {
            Engine e;
            e.prepare(48000.0);
            Program p = FACTORY[it % NFACTORY];
            if (it >= 30)
                for (int k = 0; k < NPARAM; k++) PSET(p, k, rnd(PARAMS[k].lo, PARAMS[k].hi));
            e.setProgram(p);
            e.noteOn(48, 0.9f); e.noteOn(55, 0.9f); e.noteOn(60, 0.9f); e.noteOn(64, 0.9f);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = rnd(0, NPARAM - 1); ESET(e, k, rnd(PARAMS[k].lo, PARAMS[k].hi)); }
                e.render(L.data(), R.data(), 64);
                for (int i = 0; i < 64; i++)
                    if ((!std::isfinite(L[i]) || !std::isfinite(R[i])) && nanAt < 0) nanAt = it;
            }
        }
        CHECK(nanAt < 0, "fuzz: NaN or infinity (run %d)", nanAt);
    }
    /* clicks: a switch while a chord sounds (a wave, the effect on/off, its type, a cutoff jump). Measured as the
       hiss of the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's
       usual (the brighter of before and after: a glide from one to the other is no click) - a click is a burst */
    {
        struct Ev { const char *what; int p, from, to; };
        const Ev evs[] = {
            {"DRIVE", P_DRIVE, 0, PARAMS[P_DRIVE].hi}, {"OVERDRIVE", P_OVERDRIVE, 0, PARAMS[P_OVERDRIVE].hi},
            {"WAVE", P_O1_SHAPE, 0, 127}, {"FX ON", P_FX_ON, 0, 1}, {"FX OFF", P_FX_ON, 1, 0},
                          {"FX TYPE", P_FX_TYPE, FX_DELAY, FX_CHORUS}, {"CUTOFF jump", P_CUTOFF, 120, 60}};
        float worst = 0.0f;
        const char *worstWhat = "";
        for (const auto &ev : evs) {
            Engine e;
            e.prepare(48000.0);
            Program p = FACTORY[0];
            PSET(p, ev.p, ev.from);
            if (ev.p == P_FX_TYPE) PSET(p, P_FX_ON, 1);
            if (ev.p == P_FX_ON || ev.p == P_FX_TYPE) { PSET(p, P_FX_MIX, 100); PSET(p, P_FX_TYPE, FX_CHORUS); }
            if (ev.p == P_FX_TYPE) PSET(p, P_FX_TYPE, ev.from);
            e.setProgram(p);
            e.noteOn(48, 0.9f); e.noteOn(55, 0.9f); e.noteOn(60, 0.9f);
            std::vector<float> L(48000), R(48000);
            const int W = 64;
            auto hf = [&](int w) { double s = 0; for (int i = w * W + 2; i < (w + 1) * W; i++) { float a = L[i] - 2 * L[i - 1] + L[i - 2], b = R[i] - 2 * R[i - 1] + R[i - 2]; s += a * a + b * b; } return s; };
            e.render(L.data(), R.data(), 24000);
            std::vector<double> before;
            for (int w = 19200 / W; w < 24000 / W; w++) before.push_back(hf(w));
            std::nth_element(before.begin(), before.begin() + before.size() / 2, before.end());
            ESET(e, ev.p, ev.to);
            e.render(L.data(), R.data(), 4800);
            double burst = 0;
            for (int w = 0; w < 720 / W + 1; w++) burst = std::max(burst, hf(w));
            std::vector<double> later;
            for (int w = 1440 / W; w < 3840 / W; w++) later.push_back(hf(w));
            std::nth_element(later.begin(), later.begin() + later.size() / 2, later.end());
            double usual = std::max(later[later.size() / 2], before[before.size() / 2]) + 1e-9;
            float ratio = (float)(burst / usual);
            std::printf("  click %-12s %.1f x\n", ev.what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = ev.what; }
        }
        std::printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        CHECK(worst < 20.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat, worst);
    }
#undef PSET
#undef ESET
    /* MPE: a note's own bend and slide (on its channel) move that note only; another channel leaves it alone; with
       MPE off a bend on any channel moves every note, as before */
    {
        auto render = [&](bool mpe, int bendCh, int slideCh) {
            Engine e;
            e.prepare(48000.0); e.setProgram(FACTORY[0]); e.host(false, 0.0, 120.0, false);
            e.setParam(P_CUTOFF, 300);   /* (the filter half shut and still: room for the slide to open it) */
            e.setParam(P_E1_AMT, 0);
            e.setMpe(mpe);
            e.noteChannel(3);
            e.noteOn(60, 0.8f);
            e.noteChannel(0);
            if (bendCh) e.mpeBend(bendCh, 0.5f);
            if (slideCh) e.mpeSlide(slideCh, 1.0f);
            std::vector<float> L(24000), R(24000);
            for (int i = 0; i < 24000; i += 256) e.render(L.data() + i, R.data() + i, std::min(256, 24000 - i));
            return L;
        };
        auto diff = [](const std::vector<float> &a, const std::vector<float> &b) {
            double d = 0;
            for (size_t i = 0; i < a.size(); i++) d += std::fabs((double)a[i] - b[i]);
            return d;
        };
        auto plain = render(true, 0, 0);
        double other = diff(plain, render(true, 2, 0)) + diff(plain, render(true, 0, 2));
        double own = diff(plain, render(true, 3, 0)), slide = diff(plain, render(true, 0, 3));
        double off = diff(render(false, 0, 0), render(false, 2, 0));
        std::printf("  MPE: own bend %.2f, own slide %.2f, other channel %.6f, MPE off %.2f\n", own, slide, other, off);
        CHECK(other < 1e-6, "MPE: bend/slide on another channel moved the note (%.6f)", other);
        CHECK(own > 1.0, "MPE: the note's own bend did nothing (%.3f)", own);
        CHECK(slide > 0.1, "MPE: the note's own slide did nothing (%.3f)", slide);
        CHECK(off > 1.0, "MPE off: a bend should move every note (%.3f)", off);
    }
    /* OS 2.2: every arp mode, with and without WHIPLASH, plays and lets go; WHIPLASH keeps the cycle's length */
    for (int whip = 0; whip < 2; whip++)
        for (int mode = 0; mode < NARPMODE; mode++) {
            Engine e;
            e.prepare(44100.0);
            Program p;
            programInit(p);
            p.p[P_ARP_ON] = 1;
            p.p[P_ARP_OCT] = 2;
            p.p[P_ARP_MODE] = mode;
            p.p[P_ARP_WHIP] = whip;
            p.p[P_E2_REL] = 5;
            e.setProgram(p);
            e.host(false, 0.0, 120.0, false);
            chord(e, true);
            Stats a = run(e, 44100);
            CHECK(a.rms > 0.003f && !a.nan && a.peak < 3.0f, "arp %s%s: rms %.4f peak %.2f", PARAMS[P_ARP_MODE].choice[mode],
                  whip ? " whiplash" : "", a.rms, a.peak);
            chord(e, false);
            run(e, 44100);
            CHECK(e.voicesSounding() == 0, "arp %s%s: %d voices after", PARAMS[P_ARP_MODE].choice[mode], whip ? " whiplash" : "",
                  e.voicesSounding());
        }
    /* OS 2.2: violet noise is bright (more energy up high than white) */
    {
        auto hiShare = [](int color) {
            Engine e;
            e.prepare(44100.0);
            Program p;
            programInit(p);
            p.p[P_O1_LEVEL] = 0;
            p.p[P_NOISE] = 127;
            p.p[P_NOISE_COLOR] = color;
            e.setProgram(p);
            e.noteOn(60, 1.0f);
            run(e, 4410);
            std::vector<float> L(8192), R(8192);
            e.render(L.data(), R.data(), 8192);
            double all = 0, hi = 0;
            for (int i = 1; i < 8192; i++) {
                double d = L[i] - L[i - 1];
                all += L[i] * L[i];
                hi += d * d;                     /* (a difference: the highs weigh more) */
            }
            return hi / (all + 1e-12);
        };
        double w = hiShare(NC_PINK_WHITE), v = hiShare(NC_PINK_VIOLET);
        std::printf("  noise: white %.2f, violet %.2f (high share)\n", w, v);
        CHECK(v > 1.2 * w, "violet noise not brighter than white (%.2f vs %.2f)", v, w);
    }
    /* TUNING: equal is the plain key, the others move it, the root stays */
    CHECK(tunedPitch(0, 64) == 64.0f, "tuning: equal moved a key");
    CHECK(std::fabs(tunedPitch(6, 67) - 67.0196f) < 0.001f, "tuning: Pythagorean G %.4f", tunedPitch(6, 67));
    CHECK(std::fabs(tunedPitch(10, 72) - 72.0f) < 1e-4f && std::fabs(tunedPitch(4, 79) - 72.0f) < 1e-3f,
          "tuning: octave/19-TET off (%.3f, %.3f)", tunedPitch(10, 72), tunedPitch(4, 79));
    /* the BBD's and the tapes' echoes: left and right at the same time (a late right side combs in mono), and still wide */
    for (int type : {(int)FX_BBD, (int)FX_TAPE1, (int)FX_TAPE2}) {
        Effect fx;
        fx.prepare(48000.0f);
        std::vector<float> eL(96000), eR(96000);
        uint32_t sd = 1;
        for (int i = 24000; i < 26400; i++)      /* 50 ms of noise, once the time has settled */
            eL[(size_t)i] = eR[(size_t)i] = 0.3f * rndF(sd);
        for (int i = 0; i < 96000; i += 16) {
            fx.set(true, type, 64.0f, 127.0f, 80.0f, false, 120.0f, 0.0f);
            fx.process(&eL[(size_t)i], &eR[(size_t)i], 16);
        }
        const double late = rightLateMs(eL, eR, 48000, 26400, 60000);
        const StereoCheck c = stereoCheck(eL, eR, 48000, 0, 26400);
        std::printf("  echoes: right %.2f ms late, correlation %.2f\n", late, c.corr);
        CHECK(std::fabs(late) < 0.05 && c.corr > 0.4 && c.corr < 0.97, "the echoes: %.2f ms apart, correlation %.2f", late, c.corr);
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
