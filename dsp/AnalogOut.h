#pragma once
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* The lab's output stage, always on, at the very end: what makes the whole thing sound like a big analogue polysynth
 * through a good console rather than a plugin.
 *   - EQ: the weight in the lows (a shelf with the slight bump of a transformer at ~90 Hz), a hair of the boxy
 *     low mids taken out, presence round 3 kHz, air on top;
 *   - exciter: the highs (above ~3 kHz) through a soft saturator, their new overtones mixed back in - sparkle and
 *     definition without just turning the treble up;
 *   - the console's saturation: gentle and a little asymmetric (even harmonics: warmth), linear when quiet;
 *   - its level matched: louder only where the ear wants it, not overall. */
#include <cmath>

namespace fk {

class AnalogOut
{
public:
    void prepare(double sampleRate)
    {
        sr = (float)sampleRate;
        lowShelf.shelf(sr, 95.0f, 1.9f, true);
        bump.peak(sr, 70.0f, 1.0f, 1.4f);
        box.peak(sr, 380.0f, -1.3f, 0.8f);
        pres.peak(sr, 2900.0f, 1.4f, 0.7f);
        air.shelf(sr, 10500.0f, 2.4f, false);
        exHp.hp(sr, 3200.0f);
        exLp.lp(sr, 15500.0f);
        clear();
    }
    void clear()
    {
        for (int c = 0; c < 2; c++) {
            lowShelf.z[c][0] = lowShelf.z[c][1] = bump.z[c][0] = bump.z[c][1] = box.z[c][0] = box.z[c][1] = 0.0f;
            pres.z[c][0] = pres.z[c][1] = air.z[c][0] = air.z[c][1] = exHp.z[c][0] = exHp.z[c][1] = 0.0f;
            exLp.z[c][0] = exLp.z[c][1] = 0.0f;
            dcx[c] = dcy[c] = 0.0f;
        }
    }
    void process(float *L, float *R, int n)
    {
        const float dcK = 1.0f - 2.0f * 3.14159265f * 8.0f / sr;
        for (int i = 0; i < n; i++)
            for (int c = 0; c < 2; c++) {
                float &x = c ? R[i] : L[i];
                float y = x;
                /* DC out */
                const float d = y - dcx[c] + dcK * dcy[c];
                dcx[c] = y;
                dcy[c] = d;
                y = d;
                /* the EQ */
                y = lowShelf.run(y, c);
                y = bump.run(y, c);
                y = box.run(y, c);
                y = pres.run(y, c);
                y = air.run(y, c);
                /* the exciter: the top's overtones */
                const float hi = exHp.run(y, c);
                const float sat = std::tanh(hi * 3.2f) * (1.0f / 3.2f);
                y += exLp.run((sat - hi) * 2.2f, c) + hi * 0.08f;
                /* the console: soft, a little asymmetric; level matched */
                y = (std::tanh(y * 0.92f + 0.04f) - 0.039979f) * (1.0f / 0.92f) * 1.08f;
                x = std::isfinite(y) ? y : 0.0f;
            }
    }

private:
    /* a biquad (RBJ), transposed direct form II, two channels */
    struct Bq {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {};
        float run(float x, int c)
        {
            const float y = b0 * x + z[c][0];
            z[c][0] = b1 * x - a1 * y + z[c][1];
            z[c][1] = b2 * x - a2 * y;
            return y;
        }
        void set(float B0, float B1, float B2, float A0, float A1, float A2)
        {
            b0 = B0 / A0, b1 = B1 / A0, b2 = B2 / A0, a1 = A1 / A0, a2 = A2 / A0;
        }
        void peak(float sr, float f, float db, float q)
        {
            const float A = std::pow(10.0f, db / 40.0f), w = 2.0f * 3.14159265f * f / sr, al = std::sin(w) / (2.0f * q), cs = std::cos(w);
            set(1 + al * A, -2 * cs, 1 - al * A, 1 + al / A, -2 * cs, 1 - al / A);
        }
        void shelf(float sr, float f, float db, bool low)
        {
            const float A = std::pow(10.0f, db / 40.0f), w = 2.0f * 3.14159265f * f / sr, cs = std::cos(w), sn = std::sin(w);
            const float al = sn / 2.0f * std::sqrt(2.0f), sA = 2.0f * std::sqrt(A) * al;
            if (low)
                set(A * ((A + 1) - (A - 1) * cs + sA), 2 * A * ((A - 1) - (A + 1) * cs), A * ((A + 1) - (A - 1) * cs - sA),
                    (A + 1) + (A - 1) * cs + sA, -2 * ((A - 1) + (A + 1) * cs), (A + 1) + (A - 1) * cs - sA);
            else
                set(A * ((A + 1) + (A - 1) * cs + sA), -2 * A * ((A - 1) + (A + 1) * cs), A * ((A + 1) + (A - 1) * cs - sA),
                    (A + 1) - (A - 1) * cs + sA, 2 * ((A - 1) - (A + 1) * cs), (A + 1) - (A - 1) * cs - sA);
        }
        void hp(float sr, float f)
        {
            const float w = 2.0f * 3.14159265f * f / sr, cs = std::cos(w), al = std::sin(w) / (2.0f * 0.7071f);
            set((1 + cs) / 2, -(1 + cs), (1 + cs) / 2, 1 + al, -2 * cs, 1 - al);
        }
        void lp(float sr, float f)
        {
            const float w = 2.0f * 3.14159265f * f / sr, cs = std::cos(w), al = std::sin(w) / (2.0f * 0.7071f);
            set((1 - cs) / 2, 1 - cs, (1 - cs) / 2, 1 + al, -2 * cs, 1 - al);
        }
    };
    float sr = 48000.0f;
    Bq lowShelf, bump, box, pres, air, exHp, exLp;
    float dcx[2] = {}, dcy[2] = {};
};

} // namespace fk
