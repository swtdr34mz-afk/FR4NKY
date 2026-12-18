/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "Engine.h"
#include "hy/Waves.h"
#include "f5/Fx.h"
#include "pk/Fx.h"
#include "pk/Wavetables.h"
#include "sol/fx.h"
extern "C" {
#include "tz/timezone.h"
}
#include <algorithm>
#include <cmath>

namespace tg
{
/* TREEGONE's (PROPHET 67's) band-limited step: a Kaiser-windowed sinc over 16 samples, integrated once (the step) and
 * its residual once more (the ramp's), 1024 points a sample. Made once, shared */
const float *blepTables()
{
    static const std::vector<float> t = [] {
        const int H = BL_H, OS = BL_OS, N = BL_N;
        const double fc = 0.9, beta = 8.0, pi = 3.14159265358979323846;
        auto i0 = [](double x) {
            double s = 1, term = 1;
            for (int k = 1; k < 60; k++) {
                term *= (x / (2 * k)) * (x / (2 * k));
                s += term;
            }
            return s;
        };
        std::vector<double> h(N), B(N), R(N);
        for (int i = 0; i < N; i++) {
            double x = -H + (double)i / OS, r = x / H;
            double w = std::fabs(r) <= 1 ? i0(beta * std::sqrt(1 - r * r)) / i0(beta) : 0;
            double sc = x == 0 ? 1.0 : std::sin(pi * fc * x) / (pi * fc * x);
            h[i] = fc * sc * w;
        }
        double acc = 0;
        B[0] = 0;
        for (int i = 1; i < N; i++)
            B[i] = (acc += 0.5 * (h[i - 1] + h[i]) / OS);
        double total = B[2 * H * OS];
        for (int i = 0; i < N; i++)
            B[i] /= total;
        acc = 0;
        R[0] = 0;
        for (int i = 1; i < N; i++) {
            double x0 = -H + (double)(i - 1) / OS, x1 = -H + (double)i / OS;
            double e0 = B[i - 1] - (x0 >= 0 ? 1.0 : 0.0), e1 = B[i] - (x1 >= 0 ? 1.0 : 0.0);
            if (x0 < 0 && x1 >= 0)
                e0 = B[i - 1];
            R[i] = (acc += 0.5 * (e0 + e1) / OS);
        }
        double drift = R[2 * H * OS];
        std::vector<float> out(2 * N);
        for (int i = 0; i < N; i++) {
            out[i] = (float)B[i];
            out[N + i] = (float)(R[i] - drift * std::min(1.0, (double)i / (2 * H * OS)));
        }
        out[N - 1] = 1.0f;
        out[2 * N - 1] = 0.0f;
        return out;
    }();
    return t.data();
}
} // namespace tg

namespace fk
{
using tg::clampf;
using tg::fexp2;

/* YR-1998's oscillators (its OSC 1 and OSC 2, after the JP-8000's): the super saw's seven saws, their offsets and its
 * detune and mix curves as measured on the hardware, the high-pass at the played pitch that keeps it clean */
static const float YR_OFF[7] = {-0.11002313f, -0.06288439f, -0.01952356f, 0.0f, 0.01991221f, 0.06216538f, 0.10745242f};
static float yrDetune(float x)
{
    return ((((((((((10028.7312891634f * x - 50818.8652045924f) * x + 111363.4808729368f) * x - 138150.6761080548f) * x
             + 106649.6679158292f) * x - 53046.9642751875f) * x + 17019.9518580080f) * x - 3425.0836591318f) * x
             + 404.2703938388f) * x - 24.1878824391f) * x + 0.6717417634f) * x + 0.0030115596f;
}
static inline float yrBlep(float t, float dt)
{
    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
    return 0.0f;
}
static inline float yrSaw(float t, float dt) { return 2.0f * t - 1.0f - yrBlep(t, dt); }
static inline float yrSquare(float t, float dt, float pw)
{
    float y = t < pw ? 1.0f : -1.0f;
    y += yrBlep(t, dt);
    float t2 = t - pw;
    if (t2 < 0.0f)
        t2 += 1.0f;
    return y - yrBlep(t2, dt);
}
static inline float yrTri(float t) { return 4.0f * std::fabs(t - 0.5f) - 1.0f; }
static inline float yrWrap(float t) { return t - std::floor(t); }
using tg::flushDn;
using tg::maxf;
using tg::minf;
using tg::softT;

namespace
{
constexpr float PI_F = 3.14159265358979f, TWO_PI = 6.28318530717959f;
constexpr float VOICE_GAIN = 0.4f;
const float PAN_SLOT[MAXV] = {-0.3f, 0.3f, -0.15f, 0.15f, -0.25f, 0.25f, -0.05f, 0.05f,
                              -0.2f, 0.2f, -0.1f, 0.1f, -0.28f, 0.28f, -0.02f, 0.02f};
const float UNI_DET[4] = {-1.0f, 1.0f, -0.33f, 0.33f};
const float UNI_PAN[4] = {-0.8f, 0.8f, -0.35f, 0.35f};
const float SS_DET[6] = {-1.0f, 1.0f, -0.62f, 0.62f, -0.25f, 0.25f};

inline float ktime(float v) { return 0.001f * std::pow(10000.0f, clampf(v, 0.0f, 1.0f)); }   /* 1 ms .. 10 s */
inline float coef(float sec, float sr) { return 1.0f - std::exp(-1.0f / maxf(sec * sr, 1.0f)); }
inline int stepOf(float v, int n)
{
    int i = (int)(v * (float)n);
    return i < 0 ? 0 : i >= n ? n - 1 : i;
}
inline float bipCurve(float a) { return a * std::fabs(a); }   /* (small amounts fine) */

/* PROBLEM 6's and KONSEQUENT 73's wave knob: triangle > saw > square > narrow pulse, continuously */
inline void morphWave(tg::Wave &w, float k, float pwMod)
{
    k = clampf(k, 0.0f, 1.0f);
    w.shape = 1;
    w.pk = 0.5f;
    w.sw = 0.0f;
    w.wTri = w.wSaw = w.wPul = 0.0f;
    float pw = 0.5f;
    if (k < 1.0f / 3.0f) {
        float t = k * 3.0f;
        w.wTri = 1.0f - t;
        w.wSaw = t;
    } else if (k < 2.0f / 3.0f) {
        float t = (k - 1.0f / 3.0f) * 3.0f;
        w.wSaw = 1.0f - t;
        w.wPul = t;
    } else {
        float t = (k - 2.0f / 3.0f) * 3.0f;
        w.wPul = 1.0f;
        pw = 0.5f - 0.44f * t;
    }
    w.pw = clampf(pw + pwMod, 0.04f, 0.96f);
    w.dc = w.wPul * (2.0f * w.pw - 1.0f);
}
/* TREEGONE's buttons: any of triangle, saw, pulse; the gain kept as the Trigon's (louder, not their sum) */
inline float tgWave(tg::Wave &w, float k, float pw)
{
    static const int M[7][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {0, 1, 1}, {1, 0, 1}, {1, 1, 1}};
    const int *m = M[stepOf(k, 7)];
    w.set3(m[0] != 0, m[1], m[2] != 0, pw);
    float n = (float)(m[0] + m[1] + m[2]);
    return n <= 1.0f ? 1.0f : 1.0f / std::sqrt(n * 0.8f);
}
/* SCH1T's waves (the GAIA's): 0 saw, 1 square, 2 pulse, 3 triangle, 4 sine, 5 super saw */
inline void scWave(tg::Wave &w, int f, float var)
{
    switch (f) {
    case 1: w.set3(false, 0, true, 0.5f); break;
    case 2: w.set3(false, 0, true, 0.5f - 0.44f * var); break;
    case 3: w.set3(true, 0, false, 0.5f); break;
    default: w.set3(false, 1, false, 0.5f); break;
    }
}
/* PIPAPO's wavetables: table t, position 0..1 over its five waves, read at the band-limited copy for this pitch */
inline float ppRead(int t, float pos, float ph, float inc)
{
    float maxH = 0.45f / maxf(inc, 1e-6f);
    int m = 0, H = 128;
    while ((float)H > maxH && m < pk::WT_MIPS - 1) {
        H >>= 1;
        m++;
    }
    float wp = clampf(pos, 0.0f, 1.0f) * (float)(pk::WT_WAVES - 1);
    int w0 = std::min((int)wp, pk::WT_WAVES - 2);
    float wf = wp - (float)w0;
    float x = ph * (float)pk::WT_LEN;
    int i = std::min((int)x, pk::WT_LEN - 1);
    float fr = x - (float)i;
    const float *a = pk::wtWave(t, w0, m), *b = pk::wtWave(t, w0 + 1, m);
    float ya = a[i] + fr * (a[i + 1] - a[i]), yb = b[i] + fr * (b[i + 1] - b[i]);
    return ya + wf * (yb - ya);
}
/* SOLARIUM-23A's VCOs: sine > triangle > saw > ramp > square > pulse, morphed, polyBLEP'd as its own */
inline float solBlep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
inline float solWave(float ph, float inc, float wave, float pw)
{
    const float idt = maxf(inc, 1e-6f);
    pw = clampf(pw, 0.04f, 0.96f);
    auto shape = [&](int s) -> float {
        switch (s) {
        case 0: return std::sin(TWO_PI * ph);
        case 1: return 1.0f - 4.0f * std::fabs(ph - 0.5f);
        case 2: return 2.0f * ph - 1.0f - solBlep(ph, idt);
        case 3: return -(2.0f * ph - 1.0f - solBlep(ph, idt));
        default: {
            float w = s == 4 ? pw : pw * 0.22f;
            float q = (ph < w ? 1.0f : -1.0f) + solBlep(ph, idt);
            float t2 = ph + 1.0f - w;
            q -= solBlep(t2 >= 1.0f ? t2 - 1.0f : t2, idt);
            return q;
        }
        }
    };
    float wpos = clampf(wave, 0.0f, 1.0f) * 5.0f;
    int s0 = std::min((int)wpos, 4);
    float fr = wpos - (float)s0, o = shape(s0);
    if (fr > 0.001f)
        o += fr * (shape(s0 + 1) - o);
    return o * 0.8f;
}
/* DURST's waves: group g, SCAN 0..1 through it (each wave into the next) */
inline float duRead(int g, float pos, float ph, float inc)
{
    const auto &gr = hy::WGROUP[g];
    const auto &bank = hy::WaveBank::get();
    int m = hy::mipFor(inc);
    float wp = clampf(pos, 0.0f, 1.0f) * (float)std::max(gr.count - 1, 0);
    int w0 = std::min((int)wp, std::max(gr.count - 2, 0));
    float wf = gr.count > 1 ? wp - (float)w0 : 0.0f;
    float ya = hy::readTab(bank.table(gr.first + w0, m), ph);
    if (gr.count < 2 || wf <= 0.0f)
        return ya;
    float yb = hy::readTab(bank.table(gr.first + w0 + 1, m), ph);
    return ya + wf * (yb - ya);
}
} // namespace

Engine::Engine()
{
    for (int p = 0; p < NP; p++)
        P[p] = info(p).def;
    tab = tg::blepTables();
    uint32_t s = 0x1234567u;
    for (int i = 0; i <= MAXV; i++) {
        V[i].seed = 0x9E3779B9u * (uint32_t)(i + 1);
        for (float &r : V[i].vr)
            r = tg::rndF(s);
    }
}

Engine::~Engine()
{
    if (reverb)
        tz_free(reverb);
}

void Engine::prepare(double sampleRate, int maxBlock)
{
    sr = (float)sampleRate;
    stage2.prepare(sampleRate, std::max(16, maxBlock));
    pk::wtInit();
    (void)hy::WaveBank::get();
    if (!chorus) {
        chorus = std::make_unique<pk::Fx>();
        hall = std::make_unique<pk::Fx>();
        lofi = std::make_unique<f5::Effect>();
        chorusF5 = std::make_unique<f5::Effect>();
        plate = std::make_unique<f5::Plate>();
        solFx[0] = std::make_unique<sol::EffectSlot>();
        solFx[1] = std::make_unique<sol::EffectSlot>();
    }
    chorus->prepare(sr);
    hall->prepare(sr);
    hqHall.prepare(sr);
    shimmer.prepare(sr);
    analog.prepare(sr);
    guard.prepare((float)sr);
    lofi->prepare(sr);
    chorusF5->prepare(sr);
    chP6.l.assign(8192, 0.0f);
    chP6.r.assign(8192, 0.0f);
    chP6.clear();
    plate->prepare(sr);
    solFx[0]->prepare(sr, 0x2342u);
    solFx[1]->prepare(sr, 0x2342u + 77u);
    dist.prepare(sr);
    delay.prepare(sr);
    comp.prepare(sr);
    dj.prepare(sr);
    if (!reverb)
        reverb = tz_new(sr);
    else
        tz_set_rate(reverb, sr);
    for (int p = 0; p < TZ_NPARAM; p++)
        tz_param(reverb, p, tz_param_info(p)->def);
    rvEra = -1;
    tL.assign((size_t)std::max(maxBlock, 64), 0.0f);
    for (auto *b : {&dirL, &dirR, &fltL, &fltR})
        b->assign((size_t)std::max(maxBlock, 64), 0.0f);
    routeV[0] = Voice{}, routeV[1] = Voice{};
    tR.assign((size_t)std::max(maxBlock, 64), 0.0f);
    panic();
}

/* --------------------------------------------------------------- the notes --- */
void Engine::start(Voice &v, int note, float vel, float det, float pan, float ug, int id)
{
    if (P[L2_RETRIG] >= 0.5f) {                      /* (its own LFO 2 starts over with the key) */
        static const float START2[5] = {0.25f, 0.5f, 0.5f, 0.0f, 0.0f};
        v.l2ph = START2[std::max(0, std::min(4, (int)P[L2_SHAPE]))];
    }
    const bool legato = v.on && v.gate;
    v.on = true;
    v.gate = true;
    v.sus = false;
    v.note = note;
    v.id = id;
    v.vel = vel;
    v.det = det;
    v.pan = pan;
    v.ug = ug;
    v.slot = (int)(&v - V);
    v.age = ++ageN;
    v.t = (float)note;
    float gl = P[G_GLIDE];
    if (gl <= 0.001f || lastNote < 0)
        v.p = v.t;
    else if (!legato)
        v.p = (float)lastNote;
    if (!legato) {
        v.fst = v.ast = 1;
        v.fade = 1.0f;
    }
}

void Engine::trigger(int note, float vel, float det, float pan, float ug, int id)
{
    const int n = P[G_VOICES] >= 0.5f ? 16 : 8;
    int best = -1;
    /* the same note still ringing out: that voice again */
    for (int i = 0; i < n; i++)
        if (V[i].on && !V[i].gate && V[i].note == note && V[i].id != id && !V[i].pend && V[i].det == det) {
            best = i;
            break;
        }
    if (best < 0)
        for (int i = 0; i < n; i++)
            if (!V[i].on) {
                best = i;
                break;
            }
    if (best < 0) {                                  /* taken: the oldest let go, or the oldest of all */
        uint32_t ba = 0xffffffffu;
        for (int pass = 0; pass < 2 && best < 0; pass++)
            for (int i = 0; i < n; i++) {
                const Voice &v = V[i];
                if (v.pend || (pass == 0 && v.gate))
                    continue;
                if (v.age < ba) {
                    ba = v.age;
                    best = i;
                }
            }
        if (best < 0)
            best = 0;
        Voice &v = V[best];
        v.pend = true;
        v.pnote = note;
        v.pvel = vel;
        v.pdet = det;
        v.ppan = pan;
        v.pug = ug;
        v.pid = id;
        v.gate = false;
        v.fade = minf(v.fade, 0.999f);
        return;
    }
    Voice &v = V[best];
    if (v.on && !v.gate) {                           /* (its own release: a fresh start, its phase going on) */
        v.on = false;
    }
    start(v, note, vel, det, pan, ug, id);
}

void Engine::noteOn(int note, float vel)
{
    if (vel <= 0.0f) {
        noteOff(note);
        return;
    }
    const int id = (int)(++idN & 0x7fffffff);
    if (P[L_RETRIG] >= 0.5f) {                       /* (the LFO starts over: from its zero, rising) */
        static const float START[5] = {0.25f, 0.5f, 0.0f, 0.0f, 0.0f};
        lfoPh = START[std::max(0, std::min(4, (int)P[L_SHAPE]))];
        lfoSh = tg::rndF(lfoSeed);
    }
    if (P[LS_LEVEL] > 0.0f && note < (int)P[LS_SPLIT]) {   /* LOW SPLIT: one bass voice, the last key down */
        Voice &b = V[MAXV];
        start(b, note, vel, 0.0f, 0.0f, std::min(P[LS_LEVEL], 0.999f), id);
        b.slot = MAXV;
        const float o = P[LS_OCT] >= 0.5f ? 12.0f : 0.0f;
        b.t -= o;
        if (P[G_GLIDE] <= 0.001f || lastNote < 0)
            b.p = b.t;
        lastNote = note;
        return;
    }
    if (P[G_UNISON] >= 0.5f) {
        const float d = P[G_DETUNE] * P[G_DETUNE] * 0.45f, ug = 0.55f;
        for (int u = 0; u < 4; u++)
            trigger(note, vel, UNI_DET[u] * d, UNI_PAN[u] * 0.9f, ug, id);
    } else {
        int slot = (int)(idN % MAXV);
        trigger(note, vel, 0.0f, PAN_SLOT[slot], 1.0f, id);
    }
    lastNote = note;
}

void Engine::noteOff(int note)
{
    for (auto &v : V) {
        if (v.pend && v.pnote == note) {             /* (taken for this note, not started yet: never mind) */
            v.pend = false;
            continue;
        }
        if (v.on && v.gate && v.note == note) {
            if (susOn)
                v.sus = true;
            else {
                v.gate = false;
                v.fst = v.ast = 3;
            }
        }
    }
}

void Engine::sustain(bool on)
{
    susOn = on;
    if (!on)
        for (auto &v : V)
            if (v.on && v.sus) {
                v.sus = false;
                v.gate = false;
                v.fst = v.ast = 3;
            }
}

void Engine::allOff()
{
    stage2.allOff();
    for (auto &v : V)
        if (v.on) {
            v.gate = false;
            v.sus = false;
            v.pend = false;
            v.fst = v.ast = 3;
        }
}

void Engine::panic()
{
    guard.reset();
    stage2.allOff();
    for (auto &v : V) {
        uint32_t seed = v.seed;
        float vr[6];
        std::copy(std::begin(v.vr), std::end(v.vr), vr);
        v = Voice();
        v.seed = seed;
        std::copy(vr, vr + 6, v.vr);
        v.oa.clear();
        v.ob.clear();
        v.sub.clear();
        for (auto &o : v.ss)
            o.clear();
    }
    if (chorus) {
        chorus->clear();
        hall->clear();
        hqHall.clear();
        analog.clear();
        lofi->clear();
        chorusF5->clear();
        chP6.clear();
        plate->clear();
        solFx[0]->clear();
        solFx[1]->clear();
        dist.clear();
        delay.clear();
    }
    if (reverb)
        tz_reset(reverb);
    lastNote = -1;
}

int Engine::voicesSounding() const
{
    int n = 0;
    for (const auto &v : V)
        n += v.on ? 1 : 0;
    return n;
}

/* KONSEQUENT 73's tanh (Pade 7/6, exactly +-1 from |x| = 4.97) and its antiderivative (for MULTIDRIVE's ADAA) */
static inline float k37Tanh(float x)
{
    if (x > 4.97f)
        return 1.0f;
    if (x < -4.97f)
        return -1.0f;
    float x2 = x * x;
    return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
}
static inline float k37LogCosh(float x)
{
    float a = std::fabs(x);
    return a + std::log1p(std::exp(-2.0f * a)) - 0.69314718f;
}

/* -------------------------------------------------------------- the filters --- */
/* each donor's filter, one step at the oversampled rate fs. hz: the cutoff; res 0..1 */
#ifndef MT_TOP_CUT
#define MT_TOP_CUT 0.4f
#endif
float Engine::filter(Voice &v, int src, int type, float x, float hz, float fs, float res)
{
    {   /* the resonance gives out towards the very top, as the donors' filters do now: no piercing whistle with the
         * cutoff and the resonance all the way up (from 10 kHz to 17.5 kHz; TREEGONE's ladder more, as there) */
        float t = clampf((std::log2(maxf(hz, 1.0f)) - 13.29f) * (1.0f / 0.81f), 0.0f, 1.0f);
        res *= 1.0f - (src == S_TG ? 0.7f : 0.4f) * t * (2.0f - t);
    }
    const float drive = v.drvNow;
    if (src != v.fsrc || type != v.ftype) {          /* (another filter in the slot: it starts empty) */
        std::fill(std::begin(v.s), std::end(v.s), 0.0f);
        std::fill(std::begin(v.ty), std::end(v.ty), 0.0f);
        std::fill(std::begin(v.s2), std::end(v.s2), 0.0f);
        std::fill(std::begin(v.ty2), std::end(v.ty2), 0.0f);
        v.ffb = v.ffb2 = 0.0f;
        v.emph = v.deemph = v.adu = 0.0f;
        v.a.clear();
        v.b.clear();
        v.fsrc = src;
        v.ftype = type;
    }
    switch (src) {
    case S_P6: {
        if (type == 1) {                             /* the Prophet-6's high-pass: two poles, gentle */
            float g = tg::tanW(minf(PI_F * hz / fs, 1.2f));
            v.a.step(x * (1.0f + 2.0f * drive), g, 1.45f - 0.75f * res);
            return softT(v.a.hp);
        }
        /* PROBLEM 6's low-pass: four OTA one-poles in a zero-delay loop, the input through its cubic */
        float g = tg::tanW(minf(PI_F * hz / fs, 1.2f));
        float G = g / (1.0f + g), G2 = G * G, G4 = G2 * G2, oG = 1.0f - G;
        /* (the resonance as PROBLEM 6 measured it on a Prophet-6: a full, steady sine at the top of RESONANCE, no
         * sub-sonic swell with the cutoff at its bottom; the mixer driven a little hot into it) */
        float k = 4.25f * res * (0.6f + 0.4f * res);
        {
            float t = clampf((res - 0.85f) * (1.0f / 0.15f), 0.0f, 1.0f);
            k += 1.2f * t * t;
            t = clampf((std::log2(maxf(hz, 1.0f)) - 4.64f) * (1.0f / 1.26f), 0.0f, 1.0f);
            k *= 0.55f + 0.45f * t * (2.0f - t);
        }
        {
            float hot = x * 1.12f;
            x = 1.5f * softT((hot + 0.05f * hot * hot) * (1.0f / 1.5f));
        }
        float S = G * G2 * oG * v.s[0] + G2 * oG * v.s[1] + G * oG * v.s[2] + oG * v.s[3];
        float y4 = (G4 * x + S) / (1.0f + k * G4);
        float drv = 1.0f + 3.0f * drive;
        float u = tg::sat((x - k * y4) * drv * 0.8f) / (drv * 0.8f);
        float in = u;
        for (int i = 0; i < 4; i++) {
            float rs = tg::ota(in - v.s[i]) * G;
            float y = rs + v.s[i];
            v.s[i] = y + rs;
            in = y;
        }
        return in * (1.0f + 0.25f * k);
    }
    case S_TG: {
        /* TREEGONE's three: the ladder (4 or 2 pole), LP1 OTA, the SVF (here its band) */
        const float wk = TWO_PI / fs;
        const float drv = 1.0f + 5.0f * drive * std::sqrt(drive);
        x *= drv;
        float y;
        if (type <= 1) {
            float g = 1.0f - fexp2(-wk * hz * 1.4427f * 1.08f), k = 4.3f * res;
            float fb = 0.5f * (v.s[3] + v.ffb);
            v.ffb = v.s[3];
            float u = softT(x * 0.85f - k * fb);
            float t0 = softT(v.s[0]), t1 = softT(v.s[1]), t2 = softT(v.s[2]), t3 = softT(v.s[3]);
            v.s[0] += g * (u - t0);
            v.s[1] += g * (t0 - t1);
            v.s[2] += g * (t1 - t2);
            v.s[3] += g * (t2 - t3);
            y = (type == 1 ? v.s[1] : v.s[3]) * (1.0f + 0.18f * k) * 1.2f;
        } else if (type == 2) {
            float g = 1.0f - fexp2(-wk * hz * 1.4427f * 1.06f), k = res * 1.22f;
            float fb = 0.5f * (v.s[3] + v.ffb);
            v.ffb = v.s[3];
            float u = tg::sat(x - 4.0f * k * fb);
            v.s[0] += g * tg::ota(u - v.s[0]);
            v.s[1] += g * tg::ota(v.s[0] - v.s[1]);
            v.s[2] += g * tg::ota(v.s[1] - v.s[2]);
            v.s[3] += g * tg::ota(v.s[2] - v.s[3]);
            y = v.s[3] * (1.0f + 0.45f * k);
        } else {
            float g = tg::tanW(minf(PI_F * hz / fs, 1.2f)), kd = 2.0f - 2.12f * std::pow(res, 0.8f);
            float a1 = 1.0f / (1.0f + g * (g + kd)), a2 = g * a1;
            float in = tg::sat(x);
            float v3 = in - v.s[1], v1 = a1 * v.s[0] + a2 * v3, v2 = v.s[1] + g * v1;
            v.s[0] = 3.0f * softT((2.0f * v1 - v.s[0]) * (1.0f / 3.0f));
            v.s[1] = 2.0f * v2 - v.s[1];
            y = v1 * 1.4f / (1.0f + 0.5f * res);
        }
        return y / (1.0f + 0.12f * (drv - 1.0f));
    }
    case S_PP: {
        /* PIPAPO's: OVERDRIVE before, one or two OTA state-variable stages (their damping rising with the band's
         * level: the resonance rounds off), low, band or high pass */
        if (drive > 0.0005f) {
            float dg = 1.0f + 9.0f * drive, db = 0.12f * drive, doff = pk::softT(db);
            float dc = 2.0f / (1.0f + 2.0f * drive - 1.2f * drive * drive);   /* (louder evenly as it drives, as PIPAPO's) */
            x = (pk::softTAD(x * dg * 0.5f + db, v.adu) - doff) * dc;   /* (ADAA: driven hard, little aliasing) */
        }
        const int shape = type / 2;                  /* 0 LP, 1 BP, 2 HP */
        const bool f24 = (type & 1) != 0;
        float g = tg::tanW(minf(PI_F * hz / fs, 1.2f));
        float k1 = 2.0f - 1.97f * res, k2 = 2.0f - 1.6f * res;
        auto svf = [&](float in, float kk, float *st, float &lp, float &bp, float &hp) {
            kk += 0.3f * st[2] * st[2];
            float a1 = 1.0f / (1.0f + g * (g + kk)), a2 = g * a1, a3 = g * a2;
            float v3 = in - st[1], v1 = a1 * st[0] + a2 * v3, v2 = st[1] + a2 * st[0] + a3 * v3;
            st[0] = 2.0f * v1 - st[0];
            st[1] = 2.0f * v2 - st[1];
            st[0] = 3.0f * pk::softT(st[0] * (1.0f / 3.0f));
            st[2] = v1;
            lp = v2;
            bp = v1;
            hp = in - kk * v1 - v2;
        };
        float lp, bp, hp, y;
        svf(x, k1, v.s, lp, bp, hp);
        y = shape == 0 ? lp : shape == 1 ? bp * (0.35f + 0.65f * maxf(k1, 0.03f)) * 1.6f : hp;
        if (f24) {
            float lp2, bp2, hp2;
            svf(y, k2, v.s + 3, lp2, bp2, hp2);
            y = shape == 0 ? lp2 : shape == 1 ? bp2 * (0.5f + 0.5f * k2) * 1.4f : hp2;
            if (shape == 0)
                y *= 1.0f + 0.55f * res;
        } else if (shape == 0)
            y *= 1.0f + 0.3f * res;
        return y;
    }
    case S_F5: {
        /* F1VE's: the Prophet-5 Rev 4's 4-pole (four saturating OTA stages, the resonance from the last averaged over
         * two samples), DRIVE its own stage before it (an asymmetric soft clip whose ceiling comes down as it turns,
         * anti-aliased); resonance, drive and level as F1VE matched them to a Take 5's DEEP SCAN */
        float g = 1.0f - fexp2(-TWO_PI / fs * hz * 1.4427f * 1.06f);
        const float drvC = drive;
        float k = minf(2.1f * std::pow(res, 2.27f), 0.72f) * (1.0f + 0.6f * g) * (hz / (hz + 150.0f));
        float dg = 1.0f + drvC * std::sqrt(drvC);
        const float dA = 2.0f - 1.38f * std::sqrt(drvC * std::sqrt(drvC)), dB = 0.6f * dA * drvC, dB0 = dA * softT(dB / dA);
        const float dLev = (1.0f + 0.06f * drvC) * std::pow(2.0f / dA, 0.114f);
        const float xLev = std::pow(10.0f, (4.0f * (1.0f - std::exp(-drvC / 0.06f)) - 1.5f * drvC
                                            + 1.2f * (1.0f - std::exp(-res / 0.1f))) / 20.0f);
        float pre = (dA * tg::softTAD((x * dg * 0.7f + dB) / dA, v.adu) - dB0) * 0.2f;
        float fb = 0.5f * (v.s[3] + v.ffb);
        v.ffb = v.s[3];
        float u = tg::sat(pre * (1.0f + 4.0f * k) - 4.0f * k * fb + 0.06f) - 0.0597f;
        v.s[0] += g * tg::ota(u - v.s[0]);
        v.s[1] += g * tg::ota(v.s[0] - v.s[1]);
        v.s[2] += g * tg::ota(v.s[1] - v.s[2]);
        v.s[3] += g * tg::ota(v.s[2] - v.s[3]);
        /* (0.42 and the resonance term: its level beside the other donors, old patches not jumping up) */
        return v.s[3] * (1.0f / 0.2f) * (3.5f / 1.25f) * dLev * xLev * 0.42f / (1.0f + 1.3f * k);
    }
    case S_K37: {
        /* KONSEQUENT 73's ladder, as rebuilt against a Sub 37 DEEP SCAN: four zero-delay one-pole stages (the feedback
         * solved in the same sample: no detuning, the resonance in tune), the saturation at its input as in the
         * transistor ladder, the loop gain following the cutoff; then MULTIDRIVE (OTA, then FET) anti-aliased */
        float g = tg::tanW(minf(PI_F * hz / fs, 1.2f));
        float kq = 4.6f * std::pow(res, 0.8f) * (1.0f + 0.04f * res);
        {
            float lo = std::log2(maxf(hz, 20.0f) / 20.0f);
            kq *= lo < 7.5f ? 0.8f + 0.4f * lo / 7.5f : 1.2f - 0.3f * minf(1.0f, (lo - 7.5f) / 1.9f);
        }
        float pre = fexp2(drive * 0.5f), gd = 1.0f + drive * drive * 3.0f;
        float G = g / (1.0f + g), ia = 1.0f / (1.0f + g), G2 = G * G, G4 = G2 * G2;
        float xin = x * 0.30f * pre;
        float Sg = G2 * G * ia * v.s[0] + G2 * ia * v.s[1] + G * ia * v.s[2] + ia * v.s[3];
        float y4 = (G4 * xin + Sg) / (1.0f + kq * G4);
        float u = k37Tanh(xin - kq * y4), st[4];
        for (int j = 0; j < 4; j++) {
            float vv = (u - v.s[j]) * G, y = vv + v.s[j];
            v.s[j] = y + vv;
            st[j] = y;
            u = j == 0 ? k37Tanh(y * 1.15f) / 1.15f : y;
        }
        float y = st[type & 3] * 2.02f * 1.68f * (type == 0 ? 0.85f : 1.0f);   /* (1.68: its level beside the other donors) */
        if (drive > 0.0005f) {
            float post = fexp2(drive * (-18.16f + drive * (9.49f + drive * 3.75f)) * 0.16610f)
                       * fexp2(drive * (30.10f + drive * (-45.08f + drive * 22.56f)) * 0.0831f);   /* (half its rise: y comes in hotter here) */
            float h = drive > 0.45f ? (drive - 0.45f) / 0.55f : 0.0f;
            float uu = y * gd * (1.0f + 1.2f * h) + 0.35f * drive, du = uu - v.adu;
            float yy = std::fabs(du) > 1e-3f ? (k37LogCosh(uu) - k37LogCosh(v.adu)) / du : k37Tanh(0.5f * (uu + v.adu));
            v.adu = uu;
            y = (yy - k37Tanh(0.35f * drive)) * post;
        } else
            v.adu = 0.0f;
        return y;
    }
    case S_DU: {
        /* DURST's filter 1 (its types up to the 8-pole) */
        float g = tg::tanW(minf(PI_F * hz / fs, 1.2f));
        if (drive > 0.0f)
            x = hy::softTAD(x * (1.0f + 9.0f * drive), v.adu);   /* (ADAA, as DURST: driven hard, little aliasing) */
        float y;
        switch (type) {
        case 0:
        case 1:
        case 2:
        case 7: {
            float G = g / (1.0f + g), G2 = G * G, G4 = G2 * G2, oG = 1.0f - G;
            float k = res * 4.15f;
            bool fat = type == 2;
            float xi = fat ? x * (1.0f + k) : x;
            float S = G * G2 * oG * v.s[0] + G2 * oG * v.s[1] + G * oG * v.s[2] + oG * v.s[3];
            float y4 = (G4 * xi + S) / (1.0f + k * G4);
            float u = hy::softT(xi - k * y4);
            float st[4], in = u;
            for (int i = 0; i < 4; i++) {
                float vv = (in - v.s[i]) * G;
                st[i] = vv + v.s[i];
                v.s[i] = st[i] + vv;
                in = st[i];
            }
            if (type == 7) {
                for (int i = 4; i < 8; i++) {
                    float vv = (in - v.s[i]) * G;
                    float o = vv + v.s[i];
                    v.s[i] = o + vv;
                    in = o;
                }
                y = in * (1.0f + k * 0.3f);
            } else
                y = type == 1 ? st[1] : st[3];
            if (!fat)
                y *= 1.0f + 0.2f * k;
            break;
        }
        case 3: {
            float g3 = g * 0.57735f;
            float G = g3 / (1.0f + g3), oG = 1.0f - G, G3 = G * G * G;
            float k = res * 8.6f;
            float S = G * G * oG * v.s[0] + G * oG * v.s[1] + oG * v.s[2];
            float y3 = (G3 * x + S) / (1.0f + k * G3);
            float u = hy::softT(x - k * y3);
            float st[3], in = u;
            for (int i = 0; i < 3; i++) {
                float vv = (in - v.s[i]) * G;
                st[i] = vv + v.s[i];
                v.s[i] = st[i] + vv;
                in = st[i];
            }
            y = st[2] * (1.0f + 0.15f * k);
            break;
        }
        case 4:
        case 5: {
            float k = 2.0f - res * 2.08f;
            v.a.step(x, g, k);
            v.a.ic1 = 1.3f * hy::softT(v.a.ic1 * (1.0f / 1.3f));
            y = type == 4 ? v.a.lo : v.a.hp;
            break;
        }
        default: {
            float k = 2.0f - res * 2.03f;
            v.a.step(hy::sat(x * 0.9f) * 1.1f, g, k);
            v.a.ic1 = 1.6f * hy::sat(v.a.ic1 * (1.0f / 1.6f));
            v.a.ic2 = 1.8f * hy::sat(v.a.ic2 * (1.0f / 1.8f));
            y = v.a.lo;
            break;
        }
        }
        return y;
    }
    default: {
        /* SCH1T's (the GAIA's): two state-variable stages, -12 one, -24 both; LPF, HPF, BPF, PKG */
        float g = tg::tanW(minf(PI_F * hz / fs, 1.2f));
        float cK = 2.0f - 1.96f * res, boost = 2.0f + 4.0f * res;
        const bool s24 = type == 1 || type == 3;
        const int mode = type <= 1 ? 0 : type <= 3 ? 1 : type == 4 ? 2 : 3;
        float kk = s24 ? 1.848f : cK;
        float a = 1.0f / (1.0f + g * (g + kk));
        float hp = (x - (g + kk) * v.s[0] - v.s[1]) * a;
        float bp = g * hp + v.s[0];
        v.s[0] = g * hp + bp;
        float lp = g * bp + v.s[1];
        v.s[1] = g * bp + lp;
        float y = mode == 0 ? lp : mode == 1 ? hp : mode == 2 ? kk * bp : x + boost * kk * bp;
        if (s24) {
            float a2 = 1.0f / (1.0f + g * (g + cK));
            float hp2 = (y - (g + cK) * v.s[2] - v.s[3]) * a2;
            float bp2 = g * hp2 + v.s[2];
            v.s[2] = g * hp2 + bp2;
            float lp2 = g * bp2 + v.s[3];
            v.s[3] = g * bp2 + lp2;
            y = mode == 0 ? lp2 : hp2;
        }
        float age = P[G_VINTAGE] + drive;
        return softT(y * (0.8f + age * 0.9f)) * 1.25f / (1.0f + age * 0.5f);
    }
    }
}

/* ARIA's ladder (after Huovilainen): four one-pole stages, each pair's tanh, the feedback from the last averaged,
 * part of the input in the feedback (the low end the resonance takes, partly restored); hp: the high-pass taps */
/* MATRATZE's ladder (the Matriarch's): 24 dB, zero-delay feedback, the input soft-clipped after the resonance is taken
 * off, a soft cubic between the stages (it growls when driven); hp: the 4-pole high-pass mixed from the stages */
static inline float mzSat(float x)
{
    if (x > 3.0f)
        return 1.0f;
    if (x < -3.0f)
        return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
static inline float mzLadder(float *s, float x, float G, float k, bool hp)
{
    const float S1 = (1.0f - G) * s[0], S2 = (1.0f - G) * s[1], S3 = (1.0f - G) * s[2], S4 = (1.0f - G) * s[3];
    const float G2 = G * G, sigma = G2 * G * S1 + G2 * S2 + G * S3 + S4;
    float u = (x * (1.0f + 0.55f * k) - k * sigma) / (1.0f + k * G2 * G2);
    u = mzSat(u * 0.9f) * 1.11f;
    float y[4], in = u;
    for (int i = 0; i < 4; i++) {
        const float vv = (in - s[i]) * G;
        y[i] = vv + s[i];
        s[i] = y[i] + vv;
        const float yy = clampf(y[i], -1.5f, 1.5f);
        in = yy - 0.12f * yy * yy * yy;
    }
    return hp ? u - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3] : y[3];
}

float Engine::ariaLadder(float *y, float *ty, float &fbz, float x, float g, float k, bool hp)
{
    float fb = 0.5f * (y[3] + fbz);
    fbz = y[3];
    float u = softT(x * (1.0f + 2.0f * k) - 4.0f * k * fb);
    y[0] += g * (u - ty[0]);
    ty[0] = softT(y[0]);
    y[1] += g * (ty[0] - ty[1]);
    ty[1] = softT(y[1]);
    y[2] += g * (ty[1] - ty[2]);
    ty[2] = softT(y[2]);
    y[3] += g * (ty[2] - ty[3]);
    ty[3] = softT(y[3]);
    if (hp)
        return u - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3];
    return y[3] * (1.0f + 0.6f * k);
}

/* --------------------------------------------------------------- a voice --- */
void Engine::voiceRender(Voice &v, float *L, float *R, int n, const float *lfo)
{
    const int osrc = oscSrc((int)P[OSC_SRC]);
    const int fsrc = fltSrc((int)P[FLT_SRC]), ftype = std::min((int)P[F_TYPE], filterTypeCount(fsrc) - 1);
    const float isr = 1.0f / sr, fs2 = 2.0f * sr;
    const float vint = P[G_VINTAGE];
    /* glide (per chunk) */
    {
        float gl = P[G_GLIDE];
        if (gl > 0.001f) {
            float k = coef(0.002f + 2.5f * gl * gl, sr / (float)n);
            v.p += (v.t - v.p) * k;
        } else
            v.p = v.t;
    }
    /* slow drift (SLOP on PROBLEM 6, VINTAGE everywhere; SOLARIUM's VCOs wander a few cents of their own) */
    {
        if (tg::rndU(v.seed) % 97u == 0u)
            v.driftT = tg::rndF(v.seed);
        v.drift += (v.driftT - v.drift) * 0.004f;
    }
    float slop = vint * 0.12f + (osrc == S_P6 ? P[O_CHAR] * 0.35f : 0.0f) + (osrc == S_SOL ? 0.03f : 0.0f)
                 + (osrc == S_DR ? 0.07f + 0.1f * vint : 0.0f);   /* (the CS-80's cards wander) */
    /* VCM: this voice's card (its oscillators a few cents off, filter brighter or darker, envelopes, level) */
    const swtd_vcm_card_t &card = vcm[(v.slot < 0 ? 0 : v.slot) % MAXV];
    float base = v.p + 12.0f * P[O_OCT] + bendS * P[G_BEND] + v.det + slop * (v.vr[0] + v.drift) + card.cents * 0.01f;
    float baseB = base + P[O_TUNE_B] + P[O_FINE_B] * 0.01f + slop * (v.vr[1] - v.drift) - card.cents * 0.004f;
    float lfoSemi = 12.0f * (P[L_PITCH] * P[L_PITCH] + 0.06f * mwS);
    /* PROBLEM 6: poly mod, pan spread */
    const bool p6On = P[PM_SRC] >= 0.5f;
    const float pmE = p6On ? bipCurve(P[PM_FENV]) : 0.0f, pmB = p6On ? bipCurve(P[PM_OSCB]) : 0.0f;
    const float pfA = P[PM_FREQ] >= 0.5f ? 48.0f : 0.0f, pwA = P[PM_WAVE] >= 0.5f ? 0.45f : 0.0f,
                pfC = P[PM_FILT] >= 0.5f ? 6.0f : 0.0f;
    float panBase = v.pan;
    if (p6On && v.ug >= 1.0f)                        /* (each voice its side, as far as SPREAD takes it) */
        panBase = ((v.slot & 1) ? 1.0f : -1.0f) * (0.35f + 0.65f * (float)((v.slot >> 1) % 4) / 3.0f) * P[PM_SPREAD];
    /* F1VE's MOD */
    const bool modOn = P[MOD_SRC] >= 0.5f;
    int mSrc[NMODSLOT], mDst[NMODSLOT];
    float mAmt[NMODSLOT];
    bool modAny = false;
    for (int i = 0; i < NMODSLOT; i++) {
        mSrc[i] = (int)P[M1_SRC + 3 * i];
        mDst[i] = (int)P[M1_DST + 3 * i];
        mAmt[i] = P[M1_AMT + 3 * i];
        if (!modOn || mSrc[i] == MS_OFF || mDst[i] == MD_OFF || mAmt[i] == 0.0f)
            mDst[i] = MD_OFF;
        else
            modAny = true;
    }
    const float l2hz = 0.05f * fexp2(P[L2_RATE] * 10.0f);
    const int l2shape = (int)P[L2_SHAPE];
    /* the filter's base (octaves above 20 Hz), its envelope's depth */
    float velF = 1.0f - P[F_VEL] + P[F_VEL] * v.vel;
    float cutBase = P[F_CUT] * 10.0f + P[F_KEY] * (v.p - 60.0f) / 12.0f + ccCut + 0.3f * vint * v.vr[3] + card.cutoff;
    float envAmt = P[F_ENV] * 8.0f * velF;
    float resBase = clampf(P[F_RES] + card.reso, 0.0f, 1.0f);
    float lfoF = P[L_FILT] * P[L_FILT] * 5.0f, lfoW = P[L_WAVE] * 0.5f;
    float ampVel = 1.0f - P[A_VEL] + P[A_VEL] * v.vel;
    float gain = VOICE_GAIN * v.ug * ampVel * card.level;
    /* the envelopes' rates */
    float tsc = (1.0f + 0.25f * vint * v.vr[2]) * card.env;
    float fA = coef(ktime(P[FE_A]) * tsc * 0.6f, sr), fD = coef(ktime(P[FE_D]) * tsc * 0.35f, sr),
          fR = coef(ktime(P[FE_R]) * tsc * 0.35f, sr);
    float aA = coef(ktime(P[AE_A]) * tsc * 0.6f, sr), aD = coef(ktime(P[AE_D]) * tsc * 0.35f, sr),
          aR = coef(ktime(P[AE_R]) * tsc * 0.35f, sr);
    const float fS = P[FE_S], aS = P[AE_S];
    /* the waves: what the slot's donor makes of WAVE and CHARACTER */
    const float wA = P[O_WAVE_A], wB = P[O_WAVE_B], chr = P[O_CHAR];
    const float mixB0 = P[O_MIX], fm0 = P[O_FM];
    const float gSub = P[O_SUB] * 0.5f, gNoise = P[O_NOISE] * P[O_NOISE] * 0.5f;
    const bool sync = P[O_SYNC] >= 0.5f;
    const int ppT = stepOf(chr, 60), duG = stepOf(chr, hy::NWGROUP);
    const int scA = stepOf(wA, 6), scB = stepOf(wB, 6);
    const float tgPw = 0.5f + 0.45f * (chr - 0.5f) * 2.0f;
    tg::Wave waB, wbB, wSub;
    wSub.set3(false, 0, true, 0.5f);
    float tgGa = 1.0f, tgGb = 1.0f;
    if (osrc == S_TG)
        tgGb = tgWave(wbB, wB, tgPw);
    else if (osrc == S_SC)
        scWave(wbB, scB == 5 ? 0 : scB, chr);
    else if (osrc == S_P6 || osrc == S_K37)
        morphWave(wbB, wB, 0.0f);
    else if (osrc == S_DR)                           /* (DR34MLESS: from the saw on, the CS-80's square narrowing) */
        morphWave(wbB, 1.0f / 3.0f + wB * 0.62f, 0.0f);
    const float ssD = 0.04f + 0.55f * chr * chr;     /* (the super saw's spread, semitones) */
    const float steal = 1.0f / (0.004f * sr);
    const float k37drive = 1.0f + 4.0f * chr;
    const float solPw = 0.5f + 0.45f * (chr - 0.5f) * 2.0f;
    const float post = fsrc == S_PP ? P[F_POST] : 0.0f;
    const float kEm = 1.0f - std::exp(-TWO_PI * 1200.0f / sr), pGain = 1.0f + 12.0f * post, pComp = 1.0f / std::sqrt(pGain);
    const float arOff = P[F_SPREAD] * 2.0f;          /* (ARIA: filter 2's cutoff, octaves from filter 1's) */
    /* the cutoff: from where the last chunk ended to here (no steps) */
    float cutNow = cutBase;
    if (!v.cutOk) {
        v.cutPrev = cutNow;
        v.cutOk = true;
    }
    float cutStep = (cutNow - v.cutPrev) / (float)n, cutC = v.cutPrev;
    v.cutPrev = cutNow;
    if (v.drvPrev < 0.0f)
        v.drvPrev = v.drvNow = P[F_DRIVE];
    const float drvT = P[F_DRIVE], drvK = 1.0f - std::exp(-1.0f / (0.008f * sr));   /* (8 ms: a knob, not a step) */
    if (v.resA < 0.0f)
        v.resA = v.resB = resBase;
    const float resK = 1.0f - std::exp(-1.0f / (0.012f * sr));

    for (int s = 0; s < n; s++) {
        cutC += cutStep;
        v.drvNow += (drvT - v.drvNow) * drvK;
        v.resA += (resBase - v.resA) * resK;
        v.resB += (v.resA - v.resB) * resK;
        /* the envelopes (analogue: the attack aims past the top) */
        if (v.fst == 1) {
            v.fe += (1.3f - v.fe) * fA;
            if (v.fe >= 1.0f) {
                v.fe = 1.0f;
                v.fst = 2;
            }
        } else if (v.fst == 2)
            v.fe += (fS - v.fe) * fD;
        else
            v.fe += (0.0f - v.fe) * fR;
        if (v.ast == 1) {
            v.ae += (1.3f - v.ae) * aA;
            if (v.ae >= 1.0f) {
                v.ae = 1.0f;
                v.ast = 2;
            }
        } else if (v.ast == 2)
            v.ae += (aS - v.ae) * aD;
        else
            v.ae += (0.0f - v.ae) * aR;
        float ae = v.ae;
        if (v.fade < 1.0f) {                         /* taken: out on a smooth curve, then the note it was taken for */
            v.fade -= steal;
            if (v.fade <= 0.0f) {
                v.fade = 1.0f;
                v.fe = v.ae = 0.0f;
                if (v.pend) {
                    v.pend = false;
                    v.on = false;
                    start(v, v.pnote, v.pvel, v.pdet, v.ppan, v.pug, v.pid);
                    v.p = v.t;
                } else {
                    v.on = false;
                    return;
                }
                continue;
            }
            float f = v.fade;
            ae *= f * f * (3.0f - 2.0f * f);
        }
        const float lf = lfo[s];
        /* F1VE's MOD: LFO 2 (this voice's), the four slots */
        float dP = 0, dPA = 0, dPB = 0, dWA = 0, dWB = 0, dCut = 0, dRes = 0, dMix = 0, dFm = 0, dAmp = 0, dPan = 0;
        if (modAny) {
            float ph = v.l2ph + l2hz * isr;
            if (ph >= 1.0f) {
                ph -= 1.0f;
                v.l2sh = tg::rndF(v.seed);
            }
            v.l2ph = ph;
            float l2;
            switch (l2shape) {
            case 1: l2 = 2.0f * ph - 1.0f; break;
            case 2: l2 = 1.0f - 2.0f * ph; break;
            case 3: l2 = ph < 0.5f ? 1.0f : -1.0f; break;
            case 4: l2 = v.l2sh; break;
            default: l2 = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph; break;
            }
            for (int i = 0; i < NMODSLOT; i++) {
                if (mDst[i] == MD_OFF)
                    continue;
                float src;
                switch (mSrc[i]) {
                case MS_LFO1: src = lf; break;
                case MS_LFO2: src = l2; break;
                case MS_FENV: src = v.fe; break;
                case MS_AENV: src = v.ae; break;
                case MS_VEL: src = v.vel; break;
                case MS_WHEEL: src = mwS; break;
                case MS_KEY: src = (v.p - 60.0f) / 48.0f; break;
                case MS_OSCB: src = v.obLast; break;
                default: src = tg::rndF(v.seed); break;
                }
                float m = src * mAmt[i];
                switch (mDst[i]) {
                case MD_PITCH: dP += 24.0f * m; break;
                case MD_PITCH_A: dPA += 24.0f * m; break;
                case MD_PITCH_B: dPB += 24.0f * m; break;
                case MD_WAVE_A: dWA += 0.5f * m; break;
                case MD_WAVE_B: dWB += 0.5f * m; break;
                case MD_CUTOFF: dCut += 5.0f * m; break;
                case MD_RES: dRes += 0.5f * m; break;
                case MD_MIX: dMix += 0.5f * m; break;
                case MD_FM: dFm += m; break;
                case MD_AMP: dAmp += m; break;
                default: dPan += m; break;
                }
            }
        }
        const float semiL = lfoSemi * lf + dP;
        const float mixB = clampf(mixB0 + dMix, 0.0f, 1.0f);
        const float gA = minf(1.0f, 2.0f * (1.0f - mixB)) * 0.5f, gB = minf(1.0f, 2.0f * mixB) * 0.5f;
        float pmNow = pmE * v.fe + pmB * v.obLast;
        float waveModA = lfoW * lf + pwA * pmNow + dWA, waveModB = lfoW * lf + dWB;
        float incA = minf(tg::hzOf(base + semiL + dPA + pfA * pmNow) * isr, 0.45f);
        float incB = tg::hzOf(baseB + semiL + dPB) * isr;
        /* osc A */
        float a = 0.0f, b = 0.0f;
        int wr = 0;
        float wd = 0.0f;
        switch (osrc) {
        case S_P6:
        case S_K37:
            morphWave(waB, wA + waveModA, 0.0f);
            a = v.oa.tick(tab, waB, incA, -1.0f, wr, wd);
            break;
        case S_DR:
            morphWave(waB, 1.0f / 3.0f + clampf(wA + waveModA, 0.0f, 1.0f) * 0.62f, 0.0f);
            a = v.oa.tick(tab, waB, incA, -1.0f, wr, wd);
            break;
        case S_TG:
            tgGa = tgWave(waB, wA, clampf(tgPw + waveModA, 0.04f, 0.96f));
            a = v.oa.tick(tab, waB, incA, -1.0f, wr, wd) * tgGa;
            break;
        case S_SC:
            if (scA == 4) {                          /* the sine: the BLEP oscillator's phase, a plain sine */
                tg::Wave w0;
                w0.set3(false, 0, false, 0.5f);
                v.oa.tick(tab, w0, incA, -1.0f, wr, wd);
                a = std::sin(TWO_PI * v.oa.ph);
            } else {
                scWave(waB, scA == 5 ? 0 : scA, clampf(chr + waveModA, 0.0f, 1.0f));
                a = v.oa.tick(tab, waB, incA, -1.0f, wr, wd);
                if (scA == 5) {                      /* SUPER SAW: six more, spread round it */
                    float acc = a * 0.62f;
                    for (int i = 0; i < 6; i++) {
                        int w2;
                        float d2;
                        acc += 0.3f * v.ss[i].tick(tab, waB, minf(incA * fexp2(SS_DET[i] * ssD / 12.0f), 0.45f), -1.0f, w2, d2);
                    }
                    a = acc * 0.62f;
                }
            }
            break;
        case S_YR: {                                 /* YR-1998's OSC 1 */
            const int w = stepOf(wA, 7);
            const float c1 = clampf(chr + waveModA, 0.0f, 1.0f);
            if (w == 0) {                            /* SUPER SAW: seven saws, the JP's curves, fat and glued */
                const float ssd = yrDetune(c1), c2 = 0.82f;
                const float sc = -0.55366f * c2 + 0.99785f, ss = -0.73764f * c2 * c2 + 1.2841f * c2 + 0.044372f;
                float acc = 0.0f;
                for (int j = 0; j < 7; j++) {
                    const float inc = minf(incA * (1.0f + YR_OFF[j] * ssd), 0.45f);
                    acc += yrSaw(v.yr[j], inc + 1e-6f) * (j == 3 ? sc : ss);
                    v.yr[j] += inc;
                    if (v.yr[j] >= 1.0f) {
                        v.yr[j] -= 1.0f;
                        if (j == 3) {
                            wr = 1;
                            wd = minf(v.yr[3] / incA, 0.999f);
                        }
                    }
                }
                const float hpA = 1.0f / (1.0f + TWO_PI * incA);   /* (the high-pass at the played pitch: no mud from the beating) */
                const float y = hpA * (v.yrHy + acc - v.yrHx);
                v.yrHx = acc;
                v.yrHy = y;
                a = softT(y * 0.62f) * 0.95f;        /* (a hair of the JP's output stage: the saws glued together) */
            } else {
                float ph = v.pha + incA;
                if (ph >= 1.0f) {
                    ph -= 1.0f;
                    wr = 1;
                    wd = minf(ph / incA, 0.999f);
                }
                v.pha = ph;
                switch (w) {
                case 1: {                            /* TRI MOD: three triangles drifting round each other */
                    const float tmS = c1 * c1 * 0.035f, pm = 0.15f * std::sin(TWO_PI * ph * 2.0f);
                    a = (yrTri(yrWrap(v.yrT[0] + pm)) + yrTri(yrWrap(v.yrT[1] - pm)) + yrTri(yrWrap(v.yrT[2] + pm * 0.5f))) * -0.42f;
                    v.yrT[0] = yrWrap(v.yrT[0] + incA);
                    v.yrT[1] = yrWrap(v.yrT[1] + incA * (1.0f + tmS));
                    v.yrT[2] = yrWrap(v.yrT[2] + incA * (1.0f - tmS));
                    break;
                }
                case 2: {                            /* NOISE: coloured by DETUNE */
                    const float nc = 0.02f + 0.98f * c1 * c1;
                    v.yrN += nc * (tg::rndF(v.seed) - v.yrN);
                    a = v.yrN * (1.0f + 2.0f * (1.0f - nc)) * 0.7f;
                    break;
                }
                case 3: {                            /* FEEDBACK: a saw fed back through a line a period long */
                    const float sw = yrSaw(ph, incA + 1e-6f);
                    const float len = clampf(1.25f / incA, 2.0f, 4094.0f);
                    float rp = (float)v.yrFw - len;
                    while (rp < 0.0f)
                        rp += 4096.0f;
                    const int i0 = (int)rp;
                    const float fr = rp - (float)i0;
                    const float d = v.yrFb[i0] + (v.yrFb[(i0 + 1) & 4095] - v.yrFb[i0]) * fr;
                    v.yrFl += 0.45f * (d - v.yrFl);
                    const float y = sw + c1 * 0.97f * std::tanh(v.yrFl * 1.4f);
                    v.yrFb[v.yrFw] = y;
                    v.yrFw = (v.yrFw + 1) & 4095;
                    a = y * 0.5f;
                    break;
                }
                case 4: a = yrSquare(ph, incA + 1e-6f, clampf(0.5f - 0.45f * c1, 0.05f, 0.5f)); break;
                case 5: a = yrSaw(ph, incA + 1e-6f); break;
                default: a = yrTri(ph); break;
                }
            }
            break;
        }
        case S_SOL:
        case S_PP:
        case S_DU: {
            float ph = v.pha + incA;
            if (ph >= 1.0f) {
                ph -= 1.0f;
                wr = 1;
                wd = minf(ph / incA, 0.999f);
            }
            v.pha = ph;
            if (osrc == S_SOL)
                a = solWave(ph, incA, wA + waveModA, solPw);
            else
                a = osrc == S_PP ? ppRead(ppT, wA + waveModA, ph, incA) * 0.9f : duRead(duG, wA + waveModA, ph, incA) * 0.85f;
            break;
        }
        }
        /* osc B: FM from A (linear, SOLARIUM's), synced to A */
        const float fmA = clampf(fm0 + dFm, 0.0f, 1.5f);
        if (fmA > 0.0f)
            incB *= 1.0f + fmA * 2.5f * a;
        incB = clampf(incB, 1e-7f, 0.45f);
        const float rs = sync && wr ? wd : -1.0f;
        switch (osrc) {
        case S_P6:
        case S_K37:
        case S_DR:
        case S_TG: {
            if (waveModB != 0.0f && osrc == S_DR)
                morphWave(wbB, 1.0f / 3.0f + clampf(wB + waveModB, 0.0f, 1.0f) * 0.62f, 0.0f);
            else if (waveModB != 0.0f && osrc != S_TG)
                morphWave(wbB, wB + waveModB, 0.0f);
            int w2;
            float d2;
            b = v.ob.tick(tab, wbB, incB, rs, w2, d2) * tgGb;
            break;
        }
        case S_SC: {
            int w2;
            float d2;
            if (scB == 4) {
                tg::Wave w0;
                w0.set3(false, 0, false, 0.5f);
                v.ob.tick(tab, w0, incB, rs, w2, d2);
                b = std::sin(TWO_PI * v.ob.ph);
            } else
                b = v.ob.tick(tab, wbB, incB, rs, w2, d2);
            break;
        }
        case S_YR: {                                 /* YR-1998's OSC 2 */
            float ph = rs >= 0.0f ? incB * rs : v.phb + incB;
            if (ph >= 1.0f)
                ph -= 1.0f;
            v.phb = ph;
            switch (stepOf(wB, 4)) {
            case 0: b = yrSquare(ph, incB + 1e-6f, 0.5f); break;
            case 1: b = yrSaw(ph, incB + 1e-6f); break;
            case 2: b = yrTri(ph); break;
            default:
                v.yrN2 += 0.5f * (tg::rndF(v.seed) - v.yrN2);
                b = v.yrN2 * 1.4f;
                break;
            }
            break;
        }
        default: {
            float ph = rs >= 0.0f ? incB * rs : v.phb + incB;
            if (ph >= 1.0f)
                ph -= 1.0f;
            v.phb = ph;
            if (osrc == S_SOL)
                b = solWave(ph, incB, wB + waveModB, solPw);
            else
                b = osrc == S_PP ? ppRead(ppT, wB + waveModB, ph, incB) * 0.9f : duRead(duG, wB + waveModB, ph, incB) * 0.85f;
            break;
        }
        }
        if (osrc == S_DR && chr > 0.0f) {           /* DR34MLESS's RING MOD: the two layers multiplied, in for the dry */
            const float rm = a * b * 1.8f;
            a += (rm - a) * chr;
            b *= 1.0f - chr;
        }
        v.obLast = b;
        /* the sub (a square an octave under A) and the noise */
        int w3;
        float d3;
        float sub = gSub > 0.0f ? v.sub.tick(tab, wSub, incA * 0.5f, -1.0f, w3, d3) : 0.0f;
        float x = gA * a + gB * b + gSub * sub + gNoise * tg::rndF(v.seed) + 2e-5f * tg::rndF(v.seed);
        if (osrc == S_K37)                           /* KONSEQUENT 73's mixer: driven, a little asymmetric */
            x = (softT(x * 0.5f * k37drive + 0.07f) - 0.0698860f) * 2.0f / std::sqrt(k37drive);
        /* the filter, at twice the rate */
        float oct = cutC + envAmt * v.fe + lfoF * lf + pfC * pmNow + dCut;
        float hz = minf(20.0f * fexp2(clampf(oct, -1.0f, 10.6f)), 0.42f * fs2);
        float res = clampf(v.resB + dRes, 0.0f, 1.0f);
        float yl, yr;
        float u0, u1;
        v.hb.up(x, u0, u1);
        if (fsrc == S_MT) {
            /* MATRATZE's two ladders, as the Matriarch's modes: SERIES (a high-pass, SPACING under, into the low-pass),
             * STEREO (two low-passes, left and right, SPACING apart), PARALLEL (high-pass and low-pass side by side) */
            const float sp = P[F_SPREAD] * 3.0f;
            const float oHp = ftype == 1 ? oct + sp : oct - 3.0f + sp;
            const float hz1 = minf(20.0f * fexp2(clampf(oHp, -1.0f, 10.6f)), 0.42f * fs2);
            const float g1 = std::tan(3.14159265f * hz1 / fs2), g2 = std::tan(3.14159265f * hz / fs2);
            const float G1 = g1 / (1.0f + g1), G2 = g2 / (1.0f + g2), k = 5.4f * std::pow(res, 1.7f) * (1.0f - MT_TOP_CUT * std::min(1.0f, std::max(0.0f, (std::log2(std::max(hz, 1.0f)) - 13.29f) / 0.81f)) * (2.0f - std::min(1.0f, std::max(0.0f, (std::log2(std::max(hz, 1.0f)) - 13.29f) / 0.81f))));   /* (no whistle at the top) */
            const float in[2] = {u0 * 0.8f, u1 * 0.8f};
            float l[2], r[2];
            for (int q = 0; q < 2; q++) {
                const float y1 = mzLadder(v.s, in[q], G1, k, ftype != 1);
                const float y2 = mzLadder(v.s2, ftype == 0 ? y1 : in[q], G2, k, false);
                if (ftype == 0)
                    l[q] = r[q] = y2;
                else if (ftype == 1)
                    l[q] = y1, r[q] = y2;
                else
                    l[q] = r[q] = 0.7f * (y1 + y2);
            }
            yl = v.hb.down(l[0], l[1]) * 1.2f;
            yr = v.hb2.down(r[0], r[1]) * 1.2f;
        } else if (fsrc == S_AR) {
            /* ARIA's two ladders: STEREO (1 left, 2 right), STEREO HP/LP (1 a high-pass), SERIAL, PARALLEL */
            float hz2 = minf(20.0f * fexp2(clampf(oct + arOff, -1.0f, 10.6f)), 0.42f * fs2);
            float g1 = 1.0f - std::exp(-TWO_PI * hz / fs2), g2 = 1.0f - std::exp(-TWO_PI * hz2 / fs2);
            float k = res * 1.1f * (1.0f - 0.5f * std::min(1.0f, std::max(0.0f, (std::log2(std::max(hz, 1.0f)) - 13.29f) / 0.81f)) * (2.0f - std::min(1.0f, std::max(0.0f, (std::log2(std::max(hz, 1.0f)) - 13.29f) / 0.81f)))), xi = 0.7f;   /* (no whistle at the top: CRUISE #59) */
            float o1[2], o2[2];
            const float in[2] = {u0, u1};
            for (int q = 0; q < 2; q++) {
                o1[q] = ariaLadder(v.s, v.ty, v.ffb, in[q] * xi, g1, k, ftype == 1);
                o2[q] = ariaLadder(v.s2, v.ty2, v.ffb2, ftype == 2 ? o1[q] : in[q] * xi, g2, k, false);
            }
            float l0, l1, r0, r1;
            if (ftype == 2) {
                l0 = r0 = o2[0];
                l1 = r1 = o2[1];
            } else if (ftype == 3) {
                l0 = r0 = 0.65f * (o1[0] + o2[0]);
                l1 = r1 = 0.65f * (o1[1] + o2[1]);
            } else {
                l0 = o1[0];
                l1 = o1[1];
                r0 = o2[0];
                r1 = o2[1];
            }
            yl = v.hb.down(l0, l1) * 1.3f;
            yr = v.hb2.down(r0, r1) * 1.3f;
        } else {
            u0 = filter(v, fsrc, ftype, u0, hz, fs2, res);
            u1 = filter(v, fsrc, ftype, u1, hz, fs2, res);
            yl = yr = v.hb.down(u0, u1);
        }
        if (post > 0.0005f) {                        /* PIPAPO's POST DRIVE: after the filter, bright, gritty */
            float y = 0.5f * (yl + yr);
            v.emph += kEm * (y - v.emph);
            float e = y + 1.6f * (y - v.emph);
            float z = pk::softT(e * pGain * 0.6f) * 1.4f;
            v.deemph += kEm * (z - v.deemph);
            z = z - 0.45f * (z - v.deemph);
            float m = minf(post * 6.0f, 1.0f);
            float d = m * (z * pComp * 1.5f - y);
            yl += d;
            yr += d;
        }
        float amp = ae * gain * clampf(1.0f + dAmp, 0.0f, 2.0f);
        float pan = clampf(panBase + dPan, -1.0f, 1.0f);
        float gl = minf(1.0f, 1.0f - pan), gr = minf(1.0f, 1.0f + pan);
        L[s] += yl * amp * gl;
        R[s] += yr * amp * gr;
    }
    /* finished: its amp envelope at its end */
    if (v.ast == 3 && v.ae < 2e-4f && !v.pend)
        v.on = false;
    for (float &f : v.s)
        f = flushDn(f);
    for (float &f : v.ty)
        f = flushDn(f);
    for (float &f : v.s2)
        f = flushDn(f);
    for (float &f : v.ty2)
        f = flushDn(f);
    v.ffb = flushDn(v.ffb);
    v.ffb2 = flushDn(v.ffb2);
    v.emph = flushDn(v.emph);
    v.deemph = flushDn(v.deemph);
    v.a.flush();
    v.b.flush();
    v.hb.flush();
    v.hb2.flush();
}

/* ------------------------------------------------------------- the effects --- */
/* DISTORTION (DRUMFRUIT) > CHORUS (PIPAPO) > LO-FI (F1VE) > DELAY (ARIA) > REVERB (PIPAPO's hall, F1VE's plate or
 * TIMEZONE) > SOLARIUM's effector > MASTER (HEXENKESSEL's compressor and DJ filter) */
void Engine::fxRender(float *L, float *R, int n)
{
    /* the effects in the order the panel has them (the arrows under each part move it); MASTER always last */
    int ord[NFXORDER];
    fxOrder((int)P[FX_ORDER], ord);
    for (int k = 0; k < NFXORDER; k++) {
        switch (ord[k]) {
        case 0: {
            /* DISTORTION */
            dist.process(L, R, n, P[DS_AMT], P[DS_SRC] >= 0.5f);
            break;
        }
        case 1: {
            /* CHORUS */
            const int ch = (int)std::lround(P[CH_SRC]);
            if (ch == 2) {                               /* PROBLEM 6's */
                if (chWas != 2)
                    chP6.clear();
                auto &c = chP6;
                const float hz = 0.08f * fexp2(P[CH_RATE] * 6.0f), depth = P[CH_DEPTH], mix = P[CH_MIX];
                const float k = 1.0f - std::exp(-2.0f * 3.14159265f * 7000.0f / sr);
                const unsigned M = 8191u;
                auto rd = [&](const std::vector<float> &b, float d) {
                    const float pos = (float)c.w - d;
                    const int i0 = (int)std::floor(pos);
                    const float fr = pos - (float)i0;
                    return b[(unsigned)i0 & M] * (1.0f - fr) + b[(unsigned)(i0 + 1) & M] * fr;
                };
                for (int i = 0; i < n; i++) {
                    float tl = c.ph, tr = c.ph + 0.25f;
                    if (tr >= 1.0f)
                        tr -= 1.0f;
                    tl = 1.0f - 4.0f * std::fabs(tl - 0.5f);
                    tr = 1.0f - 4.0f * std::fabs(tr - 0.5f);
                    c.l[c.w & M] = L[i];
                    c.r[c.w & M] = R[i];
                    const float wl = rd(c.l, (0.0065f + 0.0042f * depth * tl) * sr), wr = rd(c.r, (0.0065f + 0.0042f * depth * tr) * sr);
                    c.w = (c.w + 1u) & M;   /* wrapped: a growing float index lost its fraction after a minute (crackle) */
                    c.lpl += (wl - c.lpl) * k;
                    c.lpr += (wr - c.lpr) * k;
                    const float l = L[i], r = R[i];
                    L[i] = l * (1.0f - 0.35f * mix) + c.lpr * mix * 0.85f;   /* crossed: wider */
                    R[i] = r * (1.0f - 0.35f * mix) + c.lpl * mix * 0.85f;
                    c.ph += hz / sr;
                    if (c.ph >= 1.0f)
                        c.ph -= 1.0f;
                }
            } else if (ch == 3) {                        /* F1VE's (its effect 1 as a chorus), blended by LEVEL */
                if (chWas != 3)
                    chorusF5->clear();
                std::copy(L, L + n, tL.begin());
                std::copy(R, R + n, tR.begin());
                chorusF5->set(true, f5::FX_CHORUS, P[CH_RATE] * 127.0f, P[CH_DEPTH] * 127.0f, 0.62f * 127.0f, false, 120.0f, 0.0f);
                chorusF5->process(tL.data(), tR.data(), n);
                const float m = P[CH_MIX];
                for (int i = 0; i < n; i++) {
                    L[i] += (tL[(size_t)i] - L[i]) * m;
                    R[i] += (tR[(size_t)i] - R[i]) * m;
                }
            } else if (ch == 1) {
                if (chWas != 1)
                    chorus->clear();
                pk::FxSet s;
                s.dist = 0.0f;
                s.chType = (int)P[CH_TYPE];
                s.chMode = (int)P[CH_MODE];
                s.chRate = P[CH_RATE];
                s.chDepth = P[CH_DEPTH];
                s.chFb = P[CH_FB];
                s.chLevel = P[CH_MIX];
                s.dlLevel = 0.0f;
                s.rvLevel = 0.0f;
                s.route = pk::FR_PARALLEL;
                chorus->set(s);
                chorus->process(L, R, n);
            }
            chWas = ch;
            break;
        }
        case 2: {
            /* LO-FI */
            const int lf = P[LF_SRC] >= 0.5f ? 1 : 0;
            if (lf || lfWas) {
                if (lf && !lfWas)
                    lofi->clear();
                lofi->set(lf != 0, f5::FX_LOFI, P[LF_WOW] * 127.0f, P[LF_DEPTH] * 127.0f, P[LF_DRIVE] * 127.0f, false, 120.0f, 0.0f);
                lofi->process(L, R, n);
            }
            lfWas = lf;
            break;
        }
        case 3: {
            /* DELAY: the diffusion delay's wet beside the dry */
            const int dl = P[DL_SRC] >= 0.5f ? 1 : 0;
            if (dl) {
                if (!dlWas)
                    delay.clear();
                std::copy(L, L + n, tL.begin());
                std::copy(R, R + n, tR.begin());
                delay.process(tL.data(), tR.data(), n, P[DL_TIME], P[DL_FB], P[DL_DIFF], P[DL_CHAR], P[DL_MOD]);
                const float mT = P[DL_MIX] * 1.2f, mK = 1.0f - std::exp(-1.0f / (0.008f * sr));   /* (MIX glides: no zipper) */
                for (int i = 0; i < n; i++) {
                    dlMixSm += (mT - dlMixSm) * mK;
                    L[i] += dlMixSm * tL[(size_t)i];
                    R[i] += dlMixSm * tR[(size_t)i];
                }
            }
            dlWas = dl;
            break;
        }
        case 4: {
            /* REVERB */
            const int rv = (int)P[RV_SRC];
            if (rv != rvWas) {
                hall->clear();
        hqHall.clear();
                plate->clear();
                tz_reset(reverb);
                shimmer.clear();
                rvEra = -1;
            }
            if (rv == 1) {                                   /* PIPAPO's hall, made anew: a smooth modulated 8-line hall */
                hqHall.process(L, R, tL.data(), tR.data(), n, P[RV_MORPH], P[RV_DECAY], P[RV_PRE]);
                const float m = P[RV_MIX] * 1.1f;
                for (int i = 0; i < n; i++) {
                    L[i] += m * tL[(size_t)i];
                    R[i] += m * tR[(size_t)i];
                }
            } else if (rv == 2) {                            /* F1VE's plate (Dattorro's) */
                plate->set(true, P[RV_MIX] * 127.0f, (1.0f - P[RV_MORPH]) * 127.0f, P[RV_PRE] * 127.0f, P[RV_DECAY] * 127.0f, 0.0f);
                plate->process(L, R, n);
            } else if (rv == 3) {                            /* TIMEZONE */
                int era = (int)P[RV_ERA];
                if (era != rvEra) {
                    tz_param(reverb, P_ERA, (float)era);
                    rvEra = era;
                }
                tz_param(reverb, P_MIX, P[RV_MIX]);
                tz_param(reverb, P_DECAY, P[RV_DECAY]);
                tz_param(reverb, P_MORPH, P[RV_MORPH]);
                tz_param(reverb, P_PREDELAY, P[RV_PRE]);
                tz_process(reverb, L, R, tL.data(), tR.data(), n);
                std::copy(tL.begin(), tL.begin() + n, L);
                std::copy(tR.begin(), tR.begin() + n, R);
            } else if (rv == 4) {                            /* SCHALL&RAUM: its room, SHIMMER climbing an octave */
                shimmer.set(P[RV_DECAY], P[RV_MORPH], P[RV_PRE]);
                shimmer.process(L, R, tL.data(), tR.data(), n);
                const float m = P[RV_MIX] * 1.1f;
                for (int i = 0; i < n; i++) {
                    L[i] += m * tL[(size_t)i];
                    R[i] += m * tR[(size_t)i];
                }
            }
            rvWas = rv;
            break;
        }
        case 5: {
            /* SOLARIUM's effector: the left program on the left, the right on the right; BLEND its share */
            const int sx = P[SX_SRC] >= 0.5f ? 1 : 0;
            if (sx) {
                if (!sxWas) {
                    solFx[0]->clear();
                    solFx[1]->clear();
                }
                solFx[0]->select((int)P[SX_L]);
                solFx[1]->select((int)P[SX_R]);
                const float mT = P[SX_MIX], mK = 1.0f - std::exp(-1.0f / (0.008f * sr));
                for (int o = 0; o < n; o += 16) {
                    const int k = std::min(16, n - o);
                    float wl[16], wr[16];
                    solFx[0]->process(L + o, wl, k, P[SX_X], P[SX_Y], P[SX_Z]);
                    solFx[1]->process(R + o, wr, k, P[SX_X], P[SX_Y], P[SX_Z]);
                    for (int i = 0; i < k; i++) {
                        sxMixSm += (mT - sxMixSm) * mK;
                        L[o + i] += sxMixSm * (wl[i] - L[o + i]);
                        R[o + i] += sxMixSm * (wr[i] - R[o + i]);
                    }
                }
            }
            sxWas = sx;
            break;
        }
        default: break;
        }
    }
    /* MASTER: HEXENKESSEL's compressor, its DJ filter */
    if (P[MS_SRC] >= 0.5f) {
        comp.set(P[MS_THR], P[MS_RATIO], (int)P[MS_RESP], P[MS_GAIN], P[MS_BLEND]);
        for (int i = 0; i < n; i++) {
            comp.tick(L[i], R[i]);
            dj.tick(L[i], R[i], P[MS_DJ]);
        }
    }
}

/* -------------------------------------------------------------- the render --- */
void Engine::render(float *L, float *R, int n)
{
    std::fill(L, L + n, 0.0f);
    std::fill(R, R + n, 0.0f);
    {                                                /* VCM: the voice cards, always a little, more with VINTAGE */
        const float a = 0.35f + 0.65f * P[G_VINTAGE];
        if (std::fabs(a - vcmAmt) > 1e-4f) {
            vcmAmt = a;
            swtd_vcm_make(vcm, MAXV, 1, swtd_vcm_seed("fr4nky"), a);
        }
    }
    const int nv = P[G_VOICES] >= 0.5f ? 16 : 8;
    for (int i = nv; i < MAXV; i++)                  /* (fewer voices: the others let go) */
        if (V[i].on && V[i].gate) {
            V[i].gate = false;
            V[i].fst = V[i].ast = 3;
        }
    const float hzL = 0.05f * fexp2(P[L_RATE] * 9.3f);
    const int shape = (int)P[L_SHAPE];
    float lfo[CH];
    for (int o = 0; o < n; o += CH) {
        const int m = std::min(CH, n - o);
        /* the wheels (5 ms, no steps) */
        const float kc = 1.0f - std::exp(-(float)m / (0.005f * sr));
        bendS += (bendV - bendS) * kc;
        mwS += (mwV - mwS) * kc;
        /* the LFO */
        for (int s = 0; s < m; s++) {
            float ph = lfoPh + hzL / sr;
            if (ph >= 1.0f) {
                ph -= 1.0f;
                lfoSh = tg::rndF(lfoSeed);
            }
            lfoPh = ph;
            float y;
            switch (shape) {
            case 1: y = 2.0f * ph - 1.0f; break;
            case 2: y = ph < 0.5f ? 1.0f : -1.0f; break;
            case 3: y = lfoSh; break;
            case 4: y = std::sin(TWO_PI * ph); break;
            default: y = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph; break;
            }
            lfo[s] = y;
        }
        lfoOut = lfo[m - 1];
        float *l = L + o, *r = R + o;
        for (int i = 0; i <= MAXV; i++)
            if (V[i].on)
                voiceRender(V[i], l, r, m, lfo);
        const float vol = P[G_VOLUME] * P[G_VOLUME] * 2.0f;
        for (int s = 0; s < m; s++) {
            l[s] *= vol;
            r[s] *= vol;
        }
    }
    stage2.update(P);
    const int busN = (int)dirL.size();
    if (busN <= 0)   /* (not prepared yet) */
        return;
    for (int o = 0; o < n; o += busN) {              /* (in pieces the size of the buses) */
        const int m = std::min(busN, n - o);
        float *l = L + o, *r = R + o;
        std::fill(dirL.begin(), dirL.begin() + m, 0.0f);
        std::fill(dirR.begin(), dirR.begin() + m, 0.0f);
        std::fill(fltL.begin(), fltL.begin() + m, 0.0f);
        std::fill(fltR.begin(), fltR.begin() + m, 0.0f);
        /* the drone and the plates: into the effects (FX), past them (DIRECT), or through the filter first (FILTER) */
        stage2.render(l, r, dirL.data(), dirR.data(), fltL.data(), fltR.data(), m);
        routeFilter(fltL.data(), fltR.data(), m);
        for (int s = 0; s < m; s++)
            l[s] += fltL[(size_t)s], r[s] += fltR[(size_t)s];
        fxRender(l, r, m);
        for (int s = 0; s < m; s++)
            l[s] += dirL[(size_t)s], r[s] += dirR[(size_t)s];
        analog.process(l, r, m);                     /* (the lab's output stage: EQ, exciter, the console) */
        guard.process(l, r, m, false);               /* (a limiter riding the gain instead of a soft clip over everything:
                                                        never distorted, never past -3 dBFS) */
    }
}

/* the filter in the FILTER slot once more, for the drone and the plates when their ROUTE says FILTER: the same donor
 * and type, its CUTOFF, RESONANCE and DRIVE (no envelope: they have no keys). MATRATZE's and CRUISE's twin ladders
 * stand in as KONSEQUENT's (one ladder is what fits a bus) */
void Engine::routeFilter(float *l, float *r, int m)
{
    if ((int)std::lround(P[DR_ROUTE]) != RT_FILTER && (int)std::lround(P[PL_ROUTE]) != RT_FILTER)
        return;
    int src = (int)std::lround(P[FLT_SRC]), type = (int)std::lround(P[F_TYPE]);
    if (src == S_MT || src == S_AR)
        src = S_K37, type = 0;
    const float res = clampf(P[F_RES], 0.0f, 1.0f) * 0.92f;
    const float k = 1.0f - std::exp(-1.0f / (0.02f * sr));
    for (auto &v : routeV)
        v.drvNow = P[F_DRIVE];
    for (int s = 0; s < m; s++) {
        routeOct += (P[F_CUT] * 10.0f - routeOct) * k;   /* (the cutoff glides: no zipper) */
        const float hz = minf(20.0f * fexp2(clampf(routeOct, -1.0f, 10.6f)), 0.42f * sr);
        float a = filter(routeV[0], src, type, l[s] * 0.8f, hz, sr, res) * 1.25f;
        float b = filter(routeV[1], src, type, r[s] * 0.8f, hz, sr, res) * 1.25f;
        if (!std::isfinite(a) || !std::isfinite(b)) {
            a = b = 0.0f;
            routeV[0] = Voice{}, routeV[1] = Voice{};
        }
        l[s] = a, r[s] = b;
    }
}
} // namespace fk
