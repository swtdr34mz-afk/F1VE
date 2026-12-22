/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (F1VE) */
/* F1VE plays what C0PYC4T's SOUND MATCH recorded of a Take 5: the same patches (their SysEx), notes, times and moving
 * knobs, one WAV per step under the same name - to listen to side by side.
 *   c++ -O2 -std=c++17 -Idsp tests/match_render.cpp dsp/Engine.cpp dsp/Params.cpp dsp/Presets.cpp dsp/SyxImport.cpp -o match_render
 *   ./match_render steps.tsv out/
 * steps.tsv, one step a line: wav name, syx file, notes ("48,55"), velocity, hold s, whole length s, knob (- / cutoff /
 * resonance / drive: up and back while held). */
#include "Engine.h"
#include "Params.h"
#include "Presets.h"
#include "SyxImport.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

static void wav(const std::string &path, const std::vector<float> &l, const std::vector<float> &r)
{
    std::ofstream f(path, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write((const char *)&v, 4); };
    auto u16 = [&](uint16_t v) { f.write((const char *)&v, 2); };
    const uint32_t n = (uint32_t)l.size() * 8;
    f << "RIFF"; u32(36 + n); f << "WAVEfmt "; u32(16); u16(3); u16(2); u32(48000); u32(48000 * 8); u16(8); u16(32); f << "data"; u32(n);
    for (size_t i = 0; i < l.size(); ++i) {
        f.write((const char *)&l[i], 4);
        f.write((const char *)&r[i], 4);
    }
}

int main(int argc, char **argv)
{
    if (argc < 3) return 2;
    const std::string out = std::string(argv[2]) + "/";
    std::ifstream in(argv[1]);
    std::string line;
    int made = 0, bad = 0;
    while (std::getline(in, line)) {
        std::vector<std::string> c;
        std::stringstream ss(line);
        for (std::string x; std::getline(ss, x, '\t');) c.push_back(x);
        if (c.size() < 7) continue;
        std::ifstream sf(c[1], std::ios::binary);
        std::vector<uint8_t> syx((std::istreambuf_iterator<char>(sf)), std::istreambuf_iterator<char>());
        const auto progs = f5::importTake5Syx(syx.data(), syx.size());
        if (progs.empty()) { std::fprintf(stderr, "no Take 5 patch in %s\n", c[1].c_str()); ++bad; continue; }
        auto e = std::make_unique<f5::Engine>();
        e->prepare(48000.0);
        e->setProgram(progs.back());   /* (the last dump: the one asked for when it had loaded) */
        const int vel = std::atoi(c[3].c_str()), N = (int)(std::atof(c[5].c_str()) * 48000.0);
        const int on = 2400, off = on + (int)(std::atof(c[4].c_str()) * 48000.0);
        std::vector<int> notes;
        { std::stringstream ns(c[2]); for (std::string x; std::getline(ns, x, ',');) notes.push_back(std::atoi(x.c_str())); }
        const int knob = c[6] == "cutoff" ? (int)f5::P_CUTOFF : c[6] == "resonance" ? (int)f5::P_RESO : c[6] == "drive" ? (int)f5::P_DRIVE : -1;
        std::vector<float> l((size_t)N, 0.0f), r((size_t)N, 0.0f);
        /* (a second of silence first: smoothers and effects settled on the patch) */
        float a[16], b[16];
        for (int i = 0; i < 48000; i += 16) e->render(a, b, 16);
        bool isOn = false, isOff = false;
        int last = -1;
        for (int i = 0; i + 16 <= N; i += 16) {
            if (!isOn && i >= on) { for (int n : notes) e->noteOn(n, (float)vel / 127.0f); isOn = true; }
            if (!isOff && i >= off) { for (int n : notes) e->noteOff(n); isOff = true; }
            if (knob >= 0 && isOn && !isOff) {
                const float f = (float)(i - on) / (float)(off - on), k = f < 0.5f ? 2.0f * f : 2.0f - 2.0f * f;
                const auto &d = f5::PARAMS[knob];
                const int v = (int)std::lround((float)d.lo + k * (float)(d.hi - d.lo));
                if (v != last) e->setParam(knob, last = v);
            }
            e->render(&l[(size_t)i], &r[(size_t)i], 16);
        }
        wav(out + c[0], l, r);
        ++made;
    }
    std::printf("%d rendered, %d without a patch\n", made, bad);
    return bad ? 1 : 0;
}
