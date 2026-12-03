/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* The effects FR4NKY takes from plugins whose own code is C or shares names with another donor: ported here line by
 * line, their sound unchanged.
 *   DiffusionDelay  ARIA's: four allpasses a side before the line, eight in its loop (swept by six slow LFOs), the
 *                   CHARACTER filter, a vintage rack's bandwidth, a soft clip, a little crossfeed
 *   DrumDist        DRUMFRUIT's output distortion: a little bias, the lows kept out of its input, its fizz taken off
 *   Compressor      HEXENKESSEL's master compressor (soft knee, RESPONSE, GAIN, BLEND: parallel compression)
 *   DjFilter        HEXENKESSEL's DJ filter: low pass to the left of the middle, high pass to the right */
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace fk
{
namespace dn
{
constexpr float PI = 3.14159265358979f;
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline float tanhF(float x)
{
    x = clampf(x, -3.0f, 3.0f);
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* ------------------------------------------------------------- ARIA's delay --- */
class DiffusionDelay
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        static const float PRE_MS[2][NPRE] = {{1.3f, 2.9f, 4.1f, 6.7f}, {1.7f, 3.1f, 4.7f, 7.3f}};
        static const float LOOP_MS[2][NLOOP] = {{7.9f, 11.3f, 13.7f, 17.9f, 21.1f, 25.3f, 29.9f, 33.7f},
                                                {8.3f, 10.9f, 14.3f, 18.7f, 22.3f, 24.1f, 31.1f, 35.9f}};
        len = (int)(2.2f * sr) + 8;
        for (int c = 0; c < 2; c++) {
            buf[c].assign((size_t)len, 0.0f);
            t[c] = 0.3f * sr;
            for (int i = 0; i < NPRE; i++)
                pre[c][i].alloc(PRE_MS[c][i], sr);
            for (int i = 0; i < NLOOP; i++)
                loop[c][i].alloc(LOOP_MS[c][i], sr);
        }
        for (int i = 0; i < 6; i++)
            lfo[i] = (float)i / 6.0f;
        clear();
    }
    void clear()
    {
        for (int c = 0; c < 2; c++) {
            std::fill(buf[c].begin(), buf[c].end(), 0.0f);
            lp[c] = bp[c] = bw[c] = hp[c] = 0.0f;
            for (auto &l : pre[c])
                std::fill(l.b.begin(), l.b.end(), 0.0f);
            for (auto &l : loop[c])
                std::fill(l.b.begin(), l.b.end(), 0.0f);
        }
        w = 0;
    }
    /* time, feedback, diffusion, character, chorus 0..1; l, r: in, the wet out (in place) */
    void process(float *l, float *r, int n, float time, float fbk, float diffusion, float character, float chorus)
    {
        float tl = 0.001f * std::pow(2000.0f, time) * sr;
        float tgt = clampf(tl, 4.0f, (float)len - 4.0f), tgtR = clampf(tl * 1.5f, 4.0f, (float)len - 4.0f);
        float fb = clampf(fbk, 0.0f, 1.0f) * 0.98f, cross = 0.18f;
        float c = character, hz;
        int hpm = c > 0.5f;
        if (hpm)
            hz = 20.0f * std::exp2((c - 0.5f) * 2.0f * 6.3f);
        else
            hz = 200.0f * std::exp2(c * 2.0f * 6.6f);
        float g = std::tan(PI * clampf(hz, 10.0f, 0.45f * sr) / sr), K = 1.414f;
        float hd = 1.0f / (1.0f + K * g + g * g);
        int flat = std::fabs(c - 0.5f) < 0.01f;
        float gpre = diffusion * 0.62f, gloop = diffusion * 0.72f;
        float depth = chorus * 0.0016f * sr;
        float bwa = 1.0f - std::exp(-2.0f * PI * 11000.0f / sr), hpa = 1.0f - std::exp(-2.0f * PI * 35.0f / sr);
        static const float LFO_HZ[6] = {0.13f, 0.21f, 0.29f, 0.37f, 0.53f, 0.71f};
        float *io[2] = {l, r};
        const float tg[2] = {tgt, tgtR};
        for (int s = 0; s < n; s++) {
            float mods[6];
            for (int k = 0; k < 6; k++) {
                lfo[k] += LFO_HZ[k] / sr;
                if (lfo[k] >= 1.0f)
                    lfo[k] -= 1.0f;
                mods[k] = depth > 0.0f ? (std::sin(2.0f * PI * lfo[k]) + 1.0f) * 0.5f * depth : 0.0f;
            }
            float x[2];
            for (int ch = 0; ch < 2; ch++) {
                t[ch] += (tg[ch] - t[ch]) * 0.0004f;
                float pos = (float)w - t[ch];
                if (pos < 0)
                    pos += (float)len;
                int i0 = (int)pos;
                float fr = pos - (float)i0;
                if (i0 >= len)
                    i0 -= len;
                int i1 = i0 + 1 >= len ? 0 : i0 + 1;
                float v = buf[ch][(size_t)i0] + (buf[ch][(size_t)i1] - buf[ch][(size_t)i0]) * fr;
                if (!flat) {
                    float h = (v - (K + g) * lp[ch] - bp[ch]) * hd;
                    float b = g * h + lp[ch];
                    lp[ch] = g * h + b;
                    float lo = g * b + bp[ch];
                    bp[ch] = g * b + lo;
                    v = hpm ? h : lo;
                }
                if (gloop > 0.0f)
                    for (int k = 0; k < NLOOP; k++)
                        v = loop[ch][k].tick(v, gloop, mods[(k + ch * 3) % 6]);
                bw[ch] += (v - bw[ch]) * bwa;
                v = bw[ch];
                hp[ch] += (v - hp[ch]) * hpa;
                v -= hp[ch];
                x[ch] = tanhF(v);
            }
            for (int ch = 0; ch < 2; ch++) {
                float in = io[ch][s];
                if (gpre > 0.0f)
                    for (int k = 0; k < NPRE; k++)
                        in = pre[ch][k].tick(in, gpre, 0.0f);
                buf[ch][(size_t)w] = in + fb * ((1.0f - cross) * x[ch] + cross * x[1 - ch]);
            }
            if (++w >= len)
                w = 0;
            l[s] = x[0];
            r[s] = x[1];
        }
        for (int c2 = 0; c2 < 2; c2++) {
            lp[c2] = flush(lp[c2]);
            bp[c2] = flush(bp[c2]);
            bw[c2] = flush(bw[c2]);
            hp[c2] = flush(hp[c2]);
        }
    }

private:
    static constexpr int NPRE = 4, NLOOP = 8;
    static float flush(float x) { return std::fabs(x) < 1e-15f ? 0.0f : x; }
    struct Line {
        std::vector<float> b;
        int len = 1, w = 0;
        float base = 0.0f;
        void alloc(float ms, float sr)
        {
            base = ms * 0.001f * sr;
            len = (int)(base + 0.003f * sr) + 4;
            b.assign((size_t)len, 0.0f);
            w = 0;
        }
        inline float tick(float x, float g, float mod)
        {
            float pos = (float)w - (base + mod);
            if (pos < 0)
                pos += (float)len;
            int i0 = (int)pos;
            float fr = pos - (float)i0;
            if (i0 >= len)
                i0 -= len;
            int i1 = i0 + 1 >= len ? 0 : i0 + 1;
            float d = b[(size_t)i0] + (b[(size_t)i1] - b[(size_t)i0]) * fr;
            float y = -g * x + d;
            b[(size_t)w] = x + g * y;
            if (++w >= len)
                w = 0;
            return y;
        }
    };
    float sr = 44100.0f;
    std::vector<float> buf[2];
    int len = 1, w = 0;
    float t[2] = {}, lp[2] = {}, bp[2] = {}, bw[2] = {}, hp[2] = {}, lfo[6] = {};
    Line pre[2][NPRE], loop[2][NLOOP];
};

/* ------------------------------------------------------ DRUMFRUIT's distortion --- */
class DrumDist
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        lpK = 1.0f - std::exp(-2.0f * PI * 9500.0f / sr);
        preK = 1.0f - std::exp(-2.0f * PI * 60.0f / sr);
        clear();
    }
    void clear()
    {
        for (int c = 0; c < 2; c++) {
            x1[c] = F1[c] = lpS[c] = preS[c] = dcx[c] = dcy[c] = 0.0f;
        }
        mix = 0.0f;
    }
    /* amount 0..1; on: faded in and out */
    void process(float *L, float *R, int n, float amount, bool on)
    {
        const float g = 2.2f * std::pow(60.0f / 2.2f, amount);
        const float want = on ? 1.0f : 0.0f;
        for (int s = 0; s < n; s++) {
            mix += (want - mix) * 0.002f;
            if (mix < 1e-5f && !on)
                continue;
            for (int c = 0; c < 2; c++) {
                float *io = c ? R : L;
                float sum = io[s];
                preS[c] += preK * (sum - preS[c]);
                float lowCut = preS[c];
                float x = (sum - 0.35f * lowCut) * g * 0.5f + 0.12f;
                float d = adaa(c, x) - 0.119427f;
                lpS[c] += lpK * (d - lpS[c]);
                d = lpS[c] * 0.62f * 1.6f + 0.3f * lowCut;
                float o = sum + (d - sum) * mix;
                float y = o - dcx[c] + 0.9995f * dcy[c];
                dcx[c] = o;
                dcy[c] = y;
                io[s] = y;
            }
        }
    }

private:
    float adaa(int c, float x)            /* tanh, antiderivative anti-aliased (DRUMFRUIT's AdaaTanh) */
    {
        auto lcosh = [](float v) {
            float a = std::fabs(v);
            return a > 12.0f ? a - 0.693147f : std::log(std::cosh(v));
        };
        float F = lcosh(x), d = x - x1[c];
        float y = std::fabs(d) < 1e-4f ? std::tanh(0.5f * (x + x1[c])) : (F - F1[c]) / d;
        x1[c] = x;
        F1[c] = F;
        return y;
    }
    float sr = 44100.0f, lpK = 0.5f, preK = 0.01f, mix = 0.0f;
    float x1[2] = {}, F1[2] = {}, lpS[2] = {}, preS[2] = {}, dcx[2] = {}, dcy[2] = {};
};

/* --------------------------------------------------- HEXENKESSEL's compressor --- */
class Compressor
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        env = grDb = 0.0f;
        resp = -1;
    }
    void set(float threshold, float r, int response, float gain, float b)
    {
        thr = -40.0f + 40.0f * threshold;
        ratio = 1.0f + 19.0f * r * r;
        if (response != resp) {
            static const float A[3] = {0.0008f, 0.005f, 0.02f}, R[3] = {0.06f, 0.15f, 0.45f};
            resp = response < 0 ? 0 : (response > 2 ? 2 : response);
            att = std::exp(-1.0f / std::max(1e-5f, A[resp] * sr));
            rel = std::exp(-1.0f / std::max(1e-5f, R[resp] * sr));
        }
        makeup = std::pow(10.0f, 40.0f * gain * gain / 20.0f);
        blend = b;
    }
    void tick(float &l, float &r)
    {
        float lev = std::max(std::fabs(l), std::fabs(r));
        float db = 20.0f * std::log10(lev + 1e-9f);
        float c = db > env ? att : rel;
        env = db + (env - db) * c;
        const float knee = 6.0f;
        float over = env - thr, gr = 0.0f;
        if (over > knee * 0.5f)
            gr = over * (1.0f - 1.0f / ratio);
        else if (over > -knee * 0.5f) {
            float x = over + knee * 0.5f;
            gr = (1.0f - 1.0f / ratio) * x * x / (2.0f * knee);
        }
        grDb = gr;
        blendSm += (blend - blendSm) * 0.002f;
        makeSm += (makeup - makeSm) * 0.002f;
        if (blendSm < 1e-4f && blend == 0.0f)
            return;
        float g = std::pow(10.0f, -gr / 20.0f) * makeSm;
        l += (l * g - l) * blendSm;
        r += (r * g - r) * blendSm;
    }
    float reductionDb() const { return grDb; }

private:
    float sr = 48000.0f, env = 0.0f, grDb = 0.0f;
    float thr = -20.0f, ratio = 4.0f, att = 0.0f, rel = 0.0f, makeup = 1.0f, blend = 0.0f, blendSm = 0.0f, makeSm = 1.0f;
    int resp = -1;
};

/* --------------------------------------------------- HEXENKESSEL's DJ filter --- */
class DjFilter
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (auto &s : st)
            s = Svf();
        sm = 0.5f;
    }
    void tick(float &l, float &r, float knob)
    {
        sm += (knob - sm) * 0.0015f;
        const float d = (sm - 0.5f) * 2.0f, a = std::fabs(d);
        if (a > 0.015f) {
            const float t = std::min(1.0f, (a - 0.015f) / 0.985f);
            const bool lowPass = d < 0.0f;
            const float fc = lowPass ? 20000.0f * std::pow(70.0f / 20000.0f, t) : 18.0f * std::pow(7000.0f / 18.0f, t);
            const float q = 0.8f + 0.9f * std::sqrt(t);
            for (auto &s : st)
                s.set(fc, q, sr);
            st[0].tick(l);
            st[1].tick(r);
            const float fl = lowPass ? st[0].lp : st[0].hp, fr = lowPass ? st[1].lp : st[1].hp;
            const float mix = std::min(1.0f, (a - 0.015f) / 0.05f);
            l += (fl - l) * mix;
            r += (fr - r) * mix;
        } else {
            st[0].tick(l);
            st[1].tick(r);
        }
    }

private:
    struct Svf {
        float ic1 = 0, ic2 = 0, g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, lp = 0, bp = 0, hp = 0;
        void set(float fc, float q, float sr)
        {
            fc = clampf(fc, 10.0f, sr * 0.45f);
            g = std::tan(PI * fc / sr);
            k = 1.0f / std::max(0.05f, q);
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
        void tick(float v0)
        {
            float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            if (std::fabs(ic1) < 1e-15f) ic1 = 0.0f;
            if (std::fabs(ic2) < 1e-15f) ic2 = 0.0f;
            lp = v2;
            bp = v1;
            hp = v0 - k * v1 - v2;
        }
    };
    float sr = 48000.0f, sm = 0.5f;
    Svf st[2];
};
} // namespace dn
} // namespace fk
