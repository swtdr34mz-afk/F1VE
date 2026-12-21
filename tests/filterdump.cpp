/* FAKE5 measured as the Take 5 was: C0PYC4T's own plan, runner and analysis (its core, plain C++) play the engine
 * through the Take 5's NRPNs and write every step's number (cutoff Hz, attack ms ...) as "name<TAB>value" lines -
 * the same numbers C0PYC4T wrote into the Take 5's profile.json, so the two can be laid side by side.
 *   c++ -O2 -std=c++17 -Idsp -I<c0pyc4t>/core tests/measure.cpp dsp/Engine.cpp dsp/Params.cpp dsp/Presets.cpp
 *       dsp/SyxImport.cpp <c0pyc4t>/core/Copycat.cpp -o measure && ./measure > fake5.tsv */
#include "Copycat.h"
#include "Engine.h"
#include "Params.h"
#include <cstdio>
#include <map>
#include <vector>

using namespace cc;

struct Fake5Model {
    f5::Engine e;
    f5::Program prog;
    std::vector<std::pair<int64_t, Msg>> queue;
    int64_t t = 0;
    int nrpn = -1, msb = 0;
    float buf[16] = {}, bufR[16] = {};
    int pos = 16;
    Fake5Model()
    {
        e.prepare(48000.0);
        f5::programInit(prog);
        e.setProgram(prog);
    }
    void set(int p, int v)
    {
        const auto &d = f5::PARAMS[p];
        v = v < d.lo ? d.lo : v > d.hi ? d.hi : v;
        e.setParam(p, v);
    }
    /* the Take 5's NRPN numbers (its User's Guide) as FAKE5's parameters */
    void nrpnSet(int n, int v)
    {
        using namespace f5;
        static const std::map<int, int> M = {{29, P_CUTOFF}, {31, P_RESO}, {32, P_DRIVE}, {33, P_KEYAMT}, {42, P_E1_ATT}, {43, P_E1_DEC},
                                             {44, P_E1_SUS}, {45, P_E1_REL}, {47, P_E1_VEL}, {49, P_E2_ATT}, {50, P_E2_DEC}, {51, P_E2_SUS},
                                             {52, P_E2_REL}, {53, P_E2_AMT}, {54, P_E2_VEL}, {36, P_O1_LEVEL}, {37, P_O2_LEVEL}, {38, P_SUB},
                                             {4, P_GLIDE}, {56, P_UNISON}, {16, P_FX_ON}, {23, P_REV_ON}, {34, P_VINTAGE}, {163, P_ARP_ON},
                                             {61, P_LFO1 + LFO_FREQ}, {64, P_LFO1 + LFO_SYNC}};
        if (n == 46) { set(P_E1_AMT, v - 127); return; }   /* (0..254: -127..+127) */
        auto it = M.find(n);
        if (it != M.end())
            set(it->second, v);
    }
    void apply(const Msg &m)
    {
        const int st = m.d[0] & 0xF0;
        if (st == 0x90 && m.d[2] > 0) e.noteOn(m.d[1], m.d[2] / 127.0f);
        else if (st == 0x80 || (st == 0x90 && m.d[2] == 0)) e.noteOff(m.d[1]);
        else if (st == 0xB0) {
            const int c = m.d[1], v = m.d[2];
            if (c == 99) nrpn = (nrpn & 0x7F) | (v << 7);
            else if (c == 98) nrpn = (nrpn & ~0x7F) | v;
            else if (c == 6) msb = v;
            else if (c == 38) nrpnSet(nrpn, (msb << 7) | v);
            else if (c == 123) e.allOff();
        }
    }
    float tick()
    {
        if (pos >= 16) {
            for (size_t i = 0; i < queue.size();)
                if (queue[i].first <= t + 16) { apply(queue[i].second); queue.erase(queue.begin() + (long)i); }
                else ++i;
            e.render(buf, bufR, 16);
            pos = 0;
        }
        ++t;
        return 0.5f * (buf[pos] + bufR[pos++]);
    }
};

struct Sink : MidiSink {
    Fake5Model &m;
    int64_t base = 0;
    explicit Sink(Fake5Model &mm) : m(mm) {}
    void send(int offset, const Msg &msg) override { m.queue.push_back({base + offset + 144, msg}); }
};

int main(int argc, char **argv)
{
    Device d;
    for (auto &x : builtInDevices())
        if (x.name == "SEQUENTIAL TAKE 5") d = x;
    if (d.name != "SEQUENTIAL TAKE 5") { std::fprintf(stderr, "no Take 5 device\n"); return 1; }
    std::array<bool, kGroups> groups{};
    for (int g = 0; g < kGroups; g++) groups[(size_t)g] = g == G_FILTER;
    Timing tm;
    auto plan = makePlan(d, groups, argc > 1 ? std::atoi(argv[1]) : D_FINE, tm);
    Fake5Model m;
    Runner r;
    r.prepare(48000.0, 20.0f);
    r.start(d, plan, 5, tm);
    Sink sink(m);
    std::vector<float> buf(256);
    Analysis ref;
    for (int64_t blocks = 0; r.state.load() != Runner::DONE && blocks < (int64_t)48000 * 3600 / 256; ++blocks) {
        for (auto &v : buf) v = m.tick();
        const float *ch[1] = {buf.data()};
        sink.base = blocks * 256;
        r.process(ch, 1, 256, sink);
        if (r.state.load() == Runner::WAIT_GO) r.go();
        int k;
        while ((k = r.fetch()) >= 0) {
            auto &t = r.take(k);
            const Step &s = r.plan()[(size_t)t.step];
            Analysis a = analyse(monoOf(t), 48000.0, t, s, r.floorDb.load());
            if (s.test == T_FREF) ref = a;
            if (s.test == T_FILTER || s.test == T_KEYTRACK) filterResponse(a, ref, false);
            {
                auto mono = monoOf(t);
                std::string fn = std::string(argc > 2 ? argv[2] : "/tmp/fa/f1ve/") + s.name + ".raw";
                for (auto &c : fn) if (c == '%' || c == '(' || c == ')') c = '_';
                if (FILE *f = std::fopen(fn.c_str(), "wb")) { std::fwrite(mono.data(), 4, mono.size(), f); std::fclose(f); }
                std::printf("%s\n", s.name.c_str());
            }
            std::fflush(stdout);
            r.release(k);
        }
    }
    return 0;
}
