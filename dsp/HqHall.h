#pragma once
/* PIPAPO's hall, made anew: a smooth, dense, modulated hall in the manner of the big synths' studio reverbs.
 *   pre-delay -> four input diffusers (allpasses) -> an 8-line feedback delay network (Householder mixing), each line
 *   gently modulated (no metallic ringing), damped as it goes round (highs die first, lows a little longer), taken
 *   out on both sides from different lines (wide, but its centre holds).
 * size: the room (line lengths x 0.45 .. 1.6), decay: RT60 0.4 .. 14 s, pre: 0 .. 180 ms. Output: the wet only. */
#include <algorithm>
#include <cmath>
#include <vector>

namespace fk {

class HqHall
{
public:
    void prepare(double sampleRate)
    {
        sr = (float)sampleRate;
        const float k = sr / 48000.0f;
        pre.assign((size_t)(0.2f * sr) + 4, 0.0f);
        for (int i = 0; i < 4; i++)
            dif[i].assign((size_t)(DIF[i] * k) + 2, 0.0f);
        for (int i = 0; i < 8; i++)
            line[i].assign((size_t)(LEN[i] * k * 1.7f) + 64, 0.0f);
        clear();
    }
    void clear()
    {
        std::fill(pre.begin(), pre.end(), 0.0f);
        for (auto &d : dif)
            std::fill(d.begin(), d.end(), 0.0f);
        for (auto &l : line)
            std::fill(l.begin(), l.end(), 0.0f);
        for (int i = 0; i < 8; i++)
            lp[i] = hp[i] = 0.0f, ph[i] = 0.137f * (float)i;
        pw = 0;
        for (auto &w : dw)
            w = 0;
        lw = 0;
        sizeSm = -1.0f;
    }
    /* adds nothing: writes the wet into wl/wr */
    void process(const float *inL, const float *inR, float *wl, float *wr, int n, float size, float decay, float preDelay)
    {
        const float k = sr / 48000.0f;
        const float rt = 0.4f * std::pow(35.0f, decay);                 /* RT60 0.4 .. 14 s */
        const float sz = 0.45f + 1.15f * size;
        if (sizeSm < 0.0f)
            sizeSm = sz;
        const int pd = std::min((int)pre.size() - 2, (int)(preDelay * 0.18f * sr));
        const float damp = 1.0f - std::exp(-2.0f * 3.14159265f * (4500.0f + 3500.0f * (1.0f - decay)) / sr);
        const float lowk = 1.0f - std::exp(-2.0f * 3.14159265f * 25.0f / sr);
        const float modHz[8] = {0.31f, 0.43f, 0.37f, 0.53f, 0.29f, 0.47f, 0.41f, 0.59f};
        for (int s = 0; s < n; s++) {
            sizeSm += (sz - sizeSm) * 0.0005f;                          /* (the room changes size without a crack) */
            /* in: mono-ish, a little of the sides kept */
            const float x = 0.5f * (inL[s] + inR[s]), side = 0.5f * (inL[s] - inR[s]);
            const size_t P = pre.size();
            pre[pw] = x;
            float y = pre[(pw + P - (size_t)pd) % P];
            pw = (pw + 1) % P;
            /* the diffusers */
            for (int i = 0; i < 4; i++) {
                auto &d = dif[i];
                const size_t D = d.size() - 1;
                const float z = d[(dw[i] + 1) % (D + 1)];
                const float g = 0.62f;
                const float v = y + g * z;
                d[dw[i]] = v;
                y = z - g * v;
                dw[i] = (dw[i] + 1) % (D + 1);
            }
            /* the network: read each line (modulated), damp, mix (Householder), write back with the input */
            float o[8];
            for (int i = 0; i < 8; i++) {
                ph[i] += modHz[i] / sr;
                if (ph[i] >= 1.0f)
                    ph[i] -= 1.0f;
                const float len = LEN[i] * k * sizeSm + 6.0f * k * std::sin(6.2831853f * ph[i]);
                const size_t N = line[i].size();
                const float il = std::floor(len);
                const float fr = len - il;                                /* (read len samples back) */
                const unsigned long long back = lw + N - (unsigned long long)il;
                const float a = line[i][(size_t)(back % N)], b = line[i][(size_t)((back + N - 1) % N)];
                float v = a + (b - a) * fr;
                /* its decay for its length, the highs going sooner */
                const float g = std::pow(10.0f, -3.0f * (len / sr) / rt);
                lp[i] += (v - lp[i]) * damp;
                hp[i] += (lp[i] - hp[i]) * lowk;
                o[i] = (lp[i] - hp[i] * 0.6f) * g;                    /* (the lowest mud thinned a little) */
            }
            float sum = 0.0f;
            for (float v : o)
                sum += v;
            sum *= 2.0f / 8.0f;
            const size_t N0 = line[0].size();
            for (int i = 0; i < 8; i++) {
                float in = o[i] - sum;
                in += (i & 1 ? -side : side) * 0.25f + y * (i < 4 ? 0.5f : 0.45f);
                if (!std::isfinite(in))
                    in = 0.0f;
                line[i][lw % line[i].size()] = in;
            }
            lw++;
            (void)N0;
            /* out: different lines to each side */
            wl[s] = 0.42f * (o[0] + o[2] - o[4] + o[6] + 0.5f * (o[1] - o[5]));
            wr[s] = 0.42f * (o[1] + o[3] - o[5] + o[7] + 0.5f * (o[2] - o[6]));
        }
    }

private:
    static constexpr float LEN[8] = {1499.0f, 1787.0f, 2063.0f, 2311.0f, 2683.0f, 2939.0f, 3271.0f, 3613.0f};
    static constexpr float DIF[4] = {211.0f, 337.0f, 503.0f, 673.0f};
    float sr = 48000.0f, sizeSm = -1.0f;
    std::vector<float> pre, dif[4], line[8];
    size_t pw = 0, dw[4] = {};
    unsigned long long lw = 0;
    float lp[8] = {}, hp[8] = {}, ph[8] = {};
};

} // namespace fk
