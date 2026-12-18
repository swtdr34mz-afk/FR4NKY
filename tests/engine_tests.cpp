#include <cstring>
#include <string>
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* FR4NKY's engine tests, without JUCE: every factory monster at three rates, every oscillator donor with every filter
 * donor and each of its types, every effect slot, 16 voices and unison, odd buffer sizes. Each must sound, stay
 * finite and stay under the ceiling. */
#include "Engine.h"
#include "Presets.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace fk;
static int fails = 0;

struct Result {
    float peak = 0.0f;
    bool finite = true;
};

static Result play(Engine &e, double sr, int block, int notes, int seconds10 = 10)
{
    Result r;
    e.prepare(sr, 4096);
    std::vector<float> L((size_t)block), R((size_t)block);
    const int total = (int)(sr * seconds10 / 10.0);
    int t = 0, k = 0;
    while (t < total) {
        if (k == 1)
            for (int i = 0; i < notes; i++)
                e.noteOn(48 + i * 7, 0.8f);
        if (t > total * 6 / 10 && k >= 0) {
            for (int i = 0; i < notes; i++)
                e.noteOff(48 + i * 7);
            k = -1000000;
        }
        int n = std::min(block, total - t);
        e.render(L.data(), R.data(), n);
        for (int i = 0; i < n; i++) {
            if (!std::isfinite(L[(size_t)i]) || !std::isfinite(R[(size_t)i]))
                r.finite = false;
            r.peak = std::max(r.peak, std::max(std::fabs(L[(size_t)i]), std::fabs(R[(size_t)i])));
        }
        t += n;
        k++;
    }
    return r;
}

static void check(const char *what, const Result &r, float lo = 0.01f)
{
    bool ok = r.finite && r.peak > lo && r.peak < 1.2f;
    if (std::getenv("FR4NKY_VERBOSE"))
        std::printf("     %-48s peak %.3f\n", what, r.peak);
    if (!ok) {
        fails++;
        std::printf("FAIL %-48s peak %.4f %s\n", what, r.peak, r.finite ? "" : "NOT FINITE");
    }
}

/* a knob turned slowly in small host blocks (like a hand): the sound's steps at the block edges against inside them
   (1: smooth; a zipper, the crackle of an unsmoothed control, is well above) */
static bool juce_like_prefix(const char *a, const char *b) { return std::strncmp(a, b, std::strlen(b)) == 0; }
static double zipRatio(int k, int flt)
{
    const std::vector<std::pair<int, float>> base = {{DS_SRC, 1}, {CH_SRC, 2}, {LF_SRC, 1}, {DL_SRC, 1}, {RV_SRC, 3}, {SX_SRC, 1},
        {MS_SRC, 1}, {PM_SRC, 1}, {MOD_SRC, 1}, {DR_SRC, 1}, {O_MIX, 0.5f}, {F_ENV, 0.2f}, {F_DRIVE, 0.6f}, {AE_S, 0.8f}, {DS_AMT, 0.5f}};
    const char *fl = flt >= 0 ? "" : nullptr;
            const auto &in = info(k);
    Engine x;
    for (int p = 0; p < NP; p++)
        x.setParam(p, preset(0).v[p]);
    for (auto &kv : base)
        x.setParam(kv.first, kv.second);
    if (fl)
        x.setParam(FLT_SRC, (float)flt);
    if (const char *e = std::getenv("FR4NKY_ZIPRV"))
        x.setParam(RV_SRC, (float)std::atoi(e));
    if (const char *e = std::getenv("FR4NKY_ZIPCH"))
        x.setParam(CH_SRC, (float)std::atoi(e));
    x.prepare(48000.0, 64);
    for (int n : {48, 55, 60, 64})
        x.noteOn(n, 0.8f);
    std::vector<float> L(64), R(64);
    double bd = 0, ot = 0;
    int nb = 0, no = 0;
    float p1 = 0, p2 = 0, p3 = 0;
    const int blocks = 2 * 48000 / 64;
    for (int b = 0; b < blocks + 750; b++) {
        if (b >= 750) {   /* (after the attack) */
            float t = (float)(b - 750) / blocks, u = 0.5f - 0.5f * std::cos(t * 6.2832f);
            float v = std::round((0.2f + 0.6f * u) * 220.0f) / 220.0f;
            x.setParam(k, in.lo + (in.hi - in.lo) * v);
        }
        x.render(L.data(), R.data(), 64);
        for (int i = 0; i < 64; i++) {
            float y = L[(size_t)i], d = std::fabs(y - 3 * p1 + 3 * p2 - p3);
            p3 = p2, p2 = p1, p1 = y;
            if (b < 750)
                continue;
            if (i <= 2)
                bd += d, nb++;
            else if (i > 6 && i < 58)
                ot += d, no++;
        }
    }
    return (bd / nb) / (ot / no + 1e-12);
}

int main()
{
    auto t0 = std::chrono::steady_clock::now();
    Engine e;
    if (std::getenv("FR4NKY_LVL")) {   /* each filter donor's level: cutoff x resonance x drive (a saw chord) */
        for (int fsrc = 0; fsrc < 10; fsrc++)
            for (float res : {0.0f, 0.5f, 0.9f})
                for (float drv : {0.0f, 0.7f}) {
                    Engine x;
                    for (int p = 0; p < NP; p++)
                        x.setParam(p, preset(0).v[p]);
                    x.setParam(FLT_SRC, (float)fsrc);
                    x.setParam(F_TYPE, 0.0f);
                    x.setParam(F_CUT, 0.55f);
                    x.setParam(F_RES, res);
                    x.setParam(F_DRIVE, drv);
                    x.prepare(48000.0, 512);
                    for (int n : {48, 55, 60})
                        x.noteOn(n, 0.8f);
                    std::vector<float> L(512), R(512);
                    double s = 0;
                    long c = 0;
                    for (int b = 0; b < 60; b++) {
                        x.render(L.data(), R.data(), 512);
                        if (b > 20)
                            for (float y : L)
                                s += (double)y * y, c++;
                    }
                    std::printf("LVL src %d res %.1f drv %.1f %.1f dB\n", fsrc, res, drv, 10 * std::log10(s / c + 1e-20));
                }
        return 0;
    }
    if (std::getenv("FR4NKY_ZIP")) {
        const char *fl = std::getenv("FR4NKY_ZIPFLT");
        for (int k = 0; k < NP; k++)
            if (info(k).kind == K_KNOB && (!std::getenv("FR4NKY_ZIPONLY") || juce_like_prefix(info(k).id, std::getenv("FR4NKY_ZIPONLY")))) {
                double r = zipRatio(k, fl ? std::atoi(fl) : -1);
                std::printf("%s %-12s %-24s edge/inside %.2f\n", r > 1.15 ? "ZIP" : "   ", info(k).id, info(k).name, r);
            }
        return 0;
    }
    if (std::getenv("FR4NKY_SWEEP")) {
        /* every parameter, low against high, in a patch where it should matter: how much the sound changes */
        auto render = [](const std::vector<std::pair<int, float>> &set, int k, float v, std::vector<float> &out) {
            Engine x;
            for (int p = 0; p < NP; p++)
                x.setParam(p, preset(0).v[p]);
            for (auto &kv : set)
                x.setParam(kv.first, kv.second);
            if (k >= 0)
                x.setParam(k, v);
            x.prepare(48000.0, 512);
            const bool more = std::getenv("FR4NKY_SWEEP2") != nullptr;
            if (more) {   /* (the context some controls need: ten keys, bend, the wheel) */
                for (int n : {36, 43, 48, 52, 55, 59, 60, 64, 67, 71})
                    x.noteOn(n, 0.8f);
                x.bend(0.5f);
                x.modWheel(0.7f);
            } else
                for (int n : {48, 55, 60, 64})
                    x.noteOn(n, 0.8f);
            x.stage2.platesDown.store(1u | 1u << 4);
            std::vector<float> L(512), R(512);
            out.clear();
            for (int b = 0; b < 48000 / 512; b++) {
                if (b == 60) {
                    for (int n : {36, 43, 48, 52, 55, 59, 60, 64, 67, 71})
                        x.noteOff(n);
                    x.stage2.platesDown.store(0u);
                }
                x.render(L.data(), R.data(), 512);
                for (int i = 0; i < 512; i++)
                    out.push_back(L[(size_t)i]), out.push_back(R[(size_t)i]);
            }
        };
        const std::vector<std::pair<int, float>> base = {{DS_SRC, 1}, {CH_SRC, 2}, {LF_SRC, 1}, {DL_SRC, 1}, {RV_SRC, 3}, {SX_SRC, 1},
            {MS_SRC, 1}, {PM_SRC, 1}, {MOD_SRC, 1}, {DR_SRC, 1}, {O_MIX, 0.5f}, {F_ENV, 0.4f}, {M1_AMT, 0.5f}, {M2_AMT, 0.5f}, {M3_AMT, 0.5f},
            {M4_SRC, 1}, {M4_DST, 1}, {M4_AMT, 0.5f}, {MS_BLEND, 1.0f}, {PL_LEVEL, 0.7f}};
        std::vector<float> a, b;
        for (int k = 0; k < NP; k++) {
            auto set = base;
            const auto &in = info(k);
            if (k == CH_TYPE || k == CH_MODE || k == CH_FB) set.push_back({CH_SRC, 1});
            if (k == F_POST) set.push_back({FLT_SRC, 2});
            if (std::getenv("FR4NKY_SWEEP2"))
                for (auto kv : std::initializer_list<std::pair<int, float>>{{AE_S, 0.5f}, {G_UNISON, 1}, {PM_FENV, 0.6f}, {PM_OSCB, 0.6f}})
                    if (kv.first != k) set.push_back(kv);
            if (k == F_SPREAD) set.push_back({FLT_SRC, 6});
            float lo = in.lo, hi = in.hi;
            render(set, k, lo, a);
            render(set, k, hi, b);
            double d = 0, m = 0, sd = 0;
            for (size_t i = 0; i < a.size(); i++) {
                d += (a[i] - b[i]) * (a[i] - b[i]);
                m += a[i] * a[i];
            }
            for (size_t i = 0; i + 1 < a.size(); i += 2)   /* (the stereo side: what pan and width change) */
                sd += std::fabs((a[i] - a[i + 1]) - (b[i] - b[i + 1]));
            std::printf("%-12s %-24s diff %8.4f  side %10.2f\n", in.id, in.name, std::sqrt(d / (m + 1e-12)), sd);
        }
        return 0;
    }

    char name[128];
    /* the factory monsters, at three rates */
    for (int p = 0; p < presetCount(); p++)
        for (double sr : {44100.0, 48000.0, 96000.0}) {
            for (int k = 0; k < NP; k++)
                e.setParam(k, preset(p).v[k]);
            std::snprintf(name, sizeof name, "%s @%.0f", preset(p).name, sr);
            check(name, play(e, sr, 512, 3));
        }
    /* every oscillator with every filter and each of its types (the effects off) */
    for (int k = 0; k < NP; k++)
        e.setParam(k, info(k).def);
    for (int s : {CH_SRC, DL_SRC, RV_SRC, MS_SRC})
        e.setParam(s, 0);
    for (int o = 0; o < NOSC_SRC; o++)
        for (int f = 0; f < NFLT_SRC; f++)
            for (int t = 0; t < filterTypeCount(fltSrc(f)); t++) {
                e.setParam(OSC_SRC, (float)o);
                e.setParam(FLT_SRC, (float)f);
                e.setParam(F_TYPE, (float)t);
                for (float res : {0.2f, 1.0f}) {
                    e.setParam(F_RES, res);
                    e.setParam(F_DRIVE, res);
                    std::snprintf(name, sizeof name, "%s > %s %s res %.1f", srcName(oscSrc(o)), srcName(fltSrc(f)),
                                  filterTypeName(fltSrc(f), t), res);
                    check(name, play(e, 48000.0, 256, 2, 6), 0.002f);
                }
            }
    /* the waves' range (every WAVE, CHARACTER, the FM, sync, sub, noise) */
    e.setParam(F_RES, 0.3f);
    e.setParam(F_DRIVE, 0.2f);
    e.setParam(FLT_SRC, 0);
    for (int o = 0; o < NOSC_SRC; o++)
        for (float w : {0.0f, 0.5f, 1.0f}) {
            e.setParam(OSC_SRC, (float)o);
            e.setParam(O_WAVE_A, w);
            e.setParam(O_WAVE_B, 1.0f - w);
            e.setParam(O_CHAR, w);
            e.setParam(O_FM, w);
            e.setParam(O_SYNC, w > 0.4f ? 1.0f : 0.0f);
            e.setParam(O_SUB, w);
            e.setParam(O_NOISE, w);
            std::snprintf(name, sizeof name, "%s waves %.1f", srcName(oscSrc(o)), w);
            check(name, play(e, 48000.0, 128, 2, 5), 0.002f);
        }
    /* every effect slot on its own, at its extremes */
    for (int k = 0; k < NP; k++)
        e.setParam(k, info(k).def);
    for (int s : {CH_SRC, DL_SRC, RV_SRC, MS_SRC})
        e.setParam(s, 0);
    struct Fx { const char *n; int slot; float on; std::vector<int> knobs; };
    const Fx fx[] = {{"DISTORTION", DS_SRC, 1, {DS_AMT}},
                     {"CHORUS", CH_SRC, 1, {CH_RATE, CH_DEPTH, CH_FB, CH_MIX}},
                     {"LO-FI", LF_SRC, 1, {LF_WOW, LF_DEPTH, LF_DRIVE}},
                     {"DELAY", DL_SRC, 1, {DL_TIME, DL_FB, DL_DIFF, DL_CHAR, DL_MOD, DL_MIX}},
                     {"PIPAPO HALL", RV_SRC, 1, {RV_MIX, RV_DECAY, RV_MORPH, RV_PRE}},
                     {"F1VE PLATE", RV_SRC, 2, {RV_MIX, RV_DECAY, RV_MORPH, RV_PRE}},
                     {"TIMEZONE", RV_SRC, 3, {RV_MIX, RV_DECAY, RV_MORPH, RV_PRE}},
                     {"SOLARIUM FX", SX_SRC, 1, {SX_X, SX_Y, SX_Z, SX_MIX}},
                     {"MASTER", MS_SRC, 1, {MS_THR, MS_RATIO, MS_GAIN, MS_BLEND, MS_DJ}}};
    for (const auto &f : fx) {
        e.setParam(f.slot, f.on);
        for (float v : {0.0f, 1.0f}) {
            for (int k : f.knobs)
                e.setParam(k, v);
            if (f.slot == SX_SRC)
                for (int prog = 0; prog < NSOLFX; prog++) {
                    e.setParam(SX_L, (float)prog);
                    e.setParam(SX_R, (float)((prog + 5) % NSOLFX));
                    std::snprintf(name, sizeof name, "%s %s at %.0f", f.n, solFxName(prog), v);
                    check(name, play(e, 48000.0, 256, 2, 5), 0.0005f);
                }
            else {
                std::snprintf(name, sizeof name, "%s at %.0f", f.n, v);
                check(name, play(e, 48000.0, 256, 2, 8), 0.0005f);
            }
        }
        for (int k : f.knobs)
            e.setParam(k, info(k).def);
        e.setParam(f.slot, 0);
    }
    /* the MOD section: every source to every destination */
    e.setParam(MOD_SRC, 1);
    for (int s = 1; s < NMODSRC; s++)
        for (int d = 1; d < NMODDST; d++) {
            e.setParam(M1_SRC, (float)s);
            e.setParam(M1_DST, (float)d);
            e.setParam(M1_AMT, 1.0f);
            std::snprintf(name, sizeof name, "MOD %d > %d", s, d);
            check(name, play(e, 48000.0, 64, 1, 3), 0.0005f);
        }
    /* 16 voices, unison, odd blocks */
    for (int k = 0; k < NP; k++)
        e.setParam(k, preset(1).v[k]);
    e.setParam(G_VOICES, 1);
    check("16 voices, 20 notes", play(e, 48000.0, 333, 20));
    e.setParam(G_UNISON, 1);
    check("unison, 5 notes", play(e, 48000.0, 1, 5, 3));
    /* the effects' order: every permutation's number goes there and back, and the chain stays sound in a shuffled one */
    for (int i = 0; i < 720; i++) {
        int o[NFXORDER];
        fxOrder(i, o);
        if (fxOrderIndex(o) != i) {
            fails++;
            std::printf("FAIL fx order %d\n", i);
            break;
        }
    }
    for (int k = 0; k < NP; k++)
        e.setParam(k, preset(1).v[k]);
    for (int src : {DS_SRC, CH_SRC, LF_SRC, DL_SRC, RV_SRC, SX_SRC})
        e.setParam(src, 1);
    /* YR-1998's oscillators: each of OSC 1's seven and OSC 2's four, a chord, finite and sounding */
    for (int w = 0; w < 7; w++) {
        for (int k = 0; k < NP; k++)
            e.setParam(k, info(k).def);
        e.setParam(OSC_SRC, 5);
        e.setParam(O_WAVE_A, (w + 0.5f) / 7.0f);
        e.setParam(O_WAVE_B, ((w % 4) + 0.5f) / 4.0f);
        e.setParam(O_CHAR, 0.7f);
        std::snprintf(name, sizeof name, "YR-1998 osc 1 wave %d, osc 2 wave %d", w, w % 4);
        check(name, play(e, 48000.0, 256, 3, 6));
    }
    e.setParam(FX_ORDER, 517);
    check("effects reordered, all on", play(e, 48000.0, 512, 3, 10));
    e.setParam(FX_ORDER, 0);
    if (std::getenv("FR4NKY_PROBE")) {
        /* a preset played with keys and the touch plates held: 20 s to a raw file, the loudest jumps listed */
        int pi = 0;
        for (int i = 0; i < presetCount(); i++)
            if (std::string(preset(i).name) == std::getenv("FR4NKY_PROBE"))
                pi = i;
        for (int k = 0; k < NP; k++)
            e.setParam(k, preset(pi).v[k]);
        if (const char *z = std::getenv("FR4NKY_SET")) {   /* "index=value,index=value" */
            for (const char *q = z; q && *q; q = std::strchr(q, ',') ? std::strchr(q, ',') + 1 : nullptr) {
                int k; float v;
                if (std::sscanf(q, "%d=%f", &k, &v) == 2)
                    e.setParam(k, v);
            }
        }
        e.prepare(48000.0, 512);
        if (const char *one = std::getenv("FR4NKY_NOTE"))
            e.noteOn(std::atoi(one), 0.8f);
        else
            for (int n : {48, 55, 60, 64})
                e.noteOn(n, 0.8f);
        if (!std::getenv("FR4NKY_NOPLATES"))
            e.stage2.platesDown.store(1u | 1u << 4);
        if (std::getenv("FR4NKY_ONLYPLATES"))
            for (int n : {48, 55, 60, 64})
                e.noteOff(n);
        std::vector<float> L(512), R(512);
        FILE *f = std::fopen("/tmp/probe.raw", "wb");
        float prev = 0.0f;
        double busy = 0.0;
        const int secs = std::getenv("FR4NKY_SECS") ? std::atoi(std::getenv("FR4NKY_SECS")) : 20;
        for (int b = 0; b < secs * 48000 / 512; b++) {
            const auto t0 = std::chrono::steady_clock::now();
            if (const char *cs = std::getenv("FR4NKY_CUTSWEEP")) {   /* the cutoff moved like a hand on the knob, in small host blocks */
                for (int q = 0; q < 512; q += 64) {
                    e.setParam(std::getenv("FR4NKY_SWEEPP") ? std::atoi(std::getenv("FR4NKY_SWEEPP")) : (int)F_CUT, std::round((0.35f + 0.3f * std::sin((b * 512 + q) / 48000.0f * 6.2832f * (float)std::atof(cs))) * 220.0f) / 220.0f);
                    e.render(L.data() + q, R.data() + q, 64);
                }
            } else
                e.render(L.data(), R.data(), 512);
            busy += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            for (int i = 0; i < 512; i++) { std::fwrite(&L[(size_t)i], 4, 1, f); std::fwrite(&R[(size_t)i], 4, 1, f); }
            for (int i = 0; i < 512; i++) {
                const float dlt = std::fabs(L[(size_t)i] - prev);
                prev = L[(size_t)i];
                if (dlt > 0.08f)
                    std::printf("jump %.3f at %.3f s\n", dlt, (b * 512 + i) / 48000.0);
            }
        }
        std::fclose(f);
        std::printf("probe cpu: %.1f %% of real time\n", busy / secs * 100.0);
        return 0;
    }
    /* stage 2: every drone program of every donor sounds by itself (no key), stays finite and below 0 dBFS;
       the touch plates play SOLARIUM's VCOs */
    {
        for (int k = 0; k < NP; k++)
            e.setParam(k, info(k).def);
        for (int src = DR_DROHNE; src < NDRONE; src++)
            for (int p = 0; p < droneProgCount(src); p++) {
                e.setParam(DR_SRC, (float)src);
                e.setParam(DR_PROG, (float)p);
                std::snprintf(name, sizeof name, "drone %s: %s", info(DR_SRC).choices[src], droneProgName(src, p));
                check(name, play(e, 48000.0, 512, 0, 30), 0.003f);
            }
        /* the drone's cutoff: down low, the highs are gone (the difference signal: far less energy), still finite */
        {
            auto hf = [&](float cut) {
                e.setParam(DR_SRC, (float)DR_DROHNE);
                e.setParam(DR_PROG, 1);
                e.setParam(DR_CUT, cut);
                e.prepare(48000.0, 512);
                std::vector<float> L(512), R(512);
                double h = 0.0, prev = 0.0;
                bool fin = true;
                for (int b = 0; b < 2 * 48000 / 512; b++) {
                    e.render(L.data(), R.data(), 512);
                    for (int i = 0; i < 512; i++) {
                        fin = fin && std::isfinite(L[(size_t)i]);
                        if (b > 48000 / 512)            /* (after the glide) */
                            h += (L[(size_t)i] - prev) * (L[(size_t)i] - prev);
                        prev = L[(size_t)i];
                    }
                }
                return fin ? h : -1.0;
            };
            const double open = hf(1.0f), low = hf(0.25f);
            Result r;
            r.finite = open > 0.0 && low >= 0.0 && low < open * 0.2;
            r.peak = 0.5f;
            std::printf("drone cutoff: highs open %.4g, at 0.25 %.4g\n", open, low);
            check("drone cutoff takes the highs away", r);
            e.setParam(DR_CUT, 1.0f);
        }
        /* ROUTE: the drone through the FILTER (cutoff low: its highs gone), DIRECT and FX all finite; every filter donor */
        {
            auto hf = [&](int route, float cut, int flt, float res = 0.3f) {
                Engine x;
                for (int p = 0; p < NP; p++)
                    x.setParam(p, info(p).def);
                x.setParam(DR_SRC, (float)DR_DROHNE);
                x.setParam(DR_PROG, 1);
                x.setParam(DR_ROUTE, (float)route);
                x.setParam(FLT_SRC, (float)flt);
                x.setParam(F_CUT, cut);
                x.setParam(F_RES, res);
                x.prepare(48000.0, 512);
                std::vector<float> L(512), R(512);
                double h = 0.0, prev = 0.0;
                bool fin = true;
                for (int b = 0; b < 2 * 48000 / 512; b++) {
                    x.render(L.data(), R.data(), 512);
                    for (int i = 0; i < 512; i++) {
                        fin = fin && std::isfinite(L[(size_t)i]) && std::fabs(L[(size_t)i]) < 1.2f;
                        if (b > 48000 / 512)
                            h += (L[(size_t)i] - prev) * (L[(size_t)i] - prev);
                        prev = L[(size_t)i];
                    }
                }
                return fin ? h : -1.0;
            };
            Result r;
            r.finite = true;
            r.peak = 0.5f;
            for (int f = 0; f < NFLT_SRC; f++) {
                const double open = hf(RT_FILTER, 1.0f, f), low = hf(RT_FILTER, 0.2f, f);
                r.finite = r.finite && hf(RT_FILTER, 0.35f, f, 1.0f) >= 0.0;   /* (resonance at full: loud, still finite) */
                r.finite = r.finite && open > 0.0 && low >= 0.0 && low < open * 0.8;
                if (!(open > 0.0 && low >= 0.0 && low < open * 0.8))
                    std::printf("route FILTER %s: open %.4g low %.4g\n", info(FLT_SRC).choices[f], open, low);
            }
            r.finite = r.finite && hf(RT_DIRECT, 0.2f, 3) > 0.0 && hf(RT_FX, 0.2f, 3) > 0.0;
            check("drone ROUTE: FILTER darkens it (every filter donor), DIRECT and FX sound", r);
        }
        /* LOW SPLIT: a key under the split point sounds an octave down on its own voice, at its LEVEL; off at 0 */
        {
            auto low = [&](float level) {
                Engine x;
                for (int p = 0; p < NP; p++)
                    x.setParam(p, preset(0).v[p]);
                x.setParam(LS_LEVEL, level);
                x.prepare(48000.0, 512);
                x.noteOn(40, 0.8f);
                std::vector<float> L(512), R(512);
                double s = 0;
                for (int b = 0; b < 40; b++) {
                    x.render(L.data(), R.data(), 512);
                    for (float y : L) s += (double)y * y;
                }
                return std::sqrt(s);
            };
            const double off = low(0.0f), on = low(1.0f), half = low(0.5f);
            Result r;
            r.finite = on > 0.0 && off > 0.0 && half < on * 0.75 && half > on * 0.3;
            r.peak = 0.5f;
            std::printf("low split: off %.3g, level 1 %.3g, level 0.5 %.3g\n", off, on, half);
            check("LOW SPLIT plays the bass at its level", r);
        }
        /* no zipper: F1VE's DRIVE (it crackled while turned), the delay's MIX, SOLARIUM FX's BLEND, the cutoff */
        {
            const int ks[][2] = {{F_DRIVE, 5}, {DL_MIX, 0}, {SX_MIX, 0}, {F_CUT, 5}};
            for (auto &kf : ks) {
                double r = zipRatio(kf[0], kf[1]);
                Result z;
                z.finite = r < 1.12;
                z.peak = 0.5f;
                std::printf("zipper %s: %.2f\n", info(kf[0]).id, r);
                check("a knob turned by hand doesn't crackle", z);
            }
        }
        /* PROBLEM 6's chorus stays clean after minutes (its write index once grew without end: as a float it lost
           its fraction and the delay read stepped, a crackle that got worse the longer the plugin ran) */
        {
            for (int k = 0; k < NP; k++)
                e.setParam(k, preset(0).v[k]);
            e.setParam(CH_SRC, 2), e.setParam(CH_RATE, 0.76f), e.setParam(CH_DEPTH, 0.65f), e.setParam(CH_MIX, 0.68f);
            e.setParam(F_CUT, 0.3f);
            e.prepare(48000.0, 512);
            for (int n : {48, 55, 60})
                e.noteOn(n, 0.8f);
            std::vector<float> L(512), R(512);
            float x1 = 0, x2 = 0, x3 = 0;
            double early = 0.0, late = 0.0;
            const int blocks = 200 * 48000 / 512;
            for (int b = 0; b < blocks; b++) {
                e.render(L.data(), R.data(), 512);
                for (int i = 0; i < 512; i++) {
                    const float x = L[(size_t)i], d3 = x - 3 * x1 + 3 * x2 - x3;
                    x3 = x2, x2 = x1, x1 = x;
                    if (b >= 5 * 48000 / 512 && b < 15 * 48000 / 512)
                        early += (double)d3 * d3;
                    if (b >= blocks - 10 * 48000 / 512)
                        late += (double)d3 * d3;
                }
            }
            Result r;
            r.finite = early > 0.0 && late < early * 3.0;
            r.peak = 0.5f;
            std::printf("P6 chorus after 3 min: grit %.3g (start %.3g)\n", late, early);
            check("PROBLEM 6 chorus stays clean after minutes", r);
            for (int n : {48, 55, 60})
                e.noteOff(n);
        }
        e.setParam(DR_SRC, 0);
        e.prepare(48000.0, 512);
        e.stage2.platesDown.store(1u | 1u << 7);
        Result r;
        std::vector<float> L(512), R(512);
        for (int b = 0; b < 48000 / 512; b++) {
            e.render(L.data(), R.data(), 512);
            for (int i = 0; i < 512; i++) {
                r.finite = r.finite && std::isfinite(L[(size_t)i]);
                r.peak = std::max(r.peak, std::fabs(L[(size_t)i]));
            }
        }
        check("touch plates C and G", r);
        e.stage2.platesDown.store(0);
    }
    /* the cost: one second of a big patch, 8 notes */
    {
        for (int k = 0; k < NP; k++)
            e.setParam(k, preset(1).v[k]);
        e.setParam(DL_SRC, 1);
        e.setParam(SX_SRC, 1);
        e.prepare(48000.0, 512);
        for (int i = 0; i < 8; i++)
            e.noteOn(48 + i * 3, 0.8f);
        std::vector<float> L(512), R(512);
        auto a = std::chrono::steady_clock::now();
        for (int b = 0; b < 48000 / 512; b++)
            e.render(L.data(), R.data(), 512);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
        std::printf("cost: 1 s of 8 voices (ARIA filter, every effect slot) in %.1f ms\n", ms);
    }
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s (%d failed, %.1f s)\n", fails ? "FAILED" : "all passed", fails, s);
    return fails ? 1 : 0;
}
