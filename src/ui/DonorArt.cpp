/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "DonorArt.h"
#include "BinaryData.h"
#include "Render.h"
#include <cmath>
#include <mutex>
#include <vector>
#include <thread>
#include "../SwtdPicture.h"

namespace dart
{
namespace
{
const char *const NAME[NART] = {"P6", "TG", "PP", "K37", "DU", "SC", "SOL", "F5", "AR", "DF", "HK", "TZ", "LAB", "SOX", "DRO", "FK", "PCB"};
/* whose knobs: the lab's own parts wear PROBLEM 6's */
const char *const KNOBS[NART] = {"P6", "TG", "PP", "K37", "DU", "SC", "SOL", "F5", "K37", "DF", "HK", "TZ", "P6", "SOX", "DRO", "FK", "P6"};
/* each donor's knob travel (degrees, end to end) */
const float SWEEP[NART] = {275, 300, 300, 300, 300, 300, 300, 280, 300, 300, 300, 300, 275, 300, 300, 300, 275};
/* how old each donor's knobs look in the lab (1: decades of it; HEXENKESSEL's were photographed worn already) */
const float AGE[NART] = {0.8f, 0.8f, 0.8f, 0.72f, 0.8f, 0.8f, 0.72f, 0.8f, 0.72f, 0.64f, 0.3f, 0.72f, 1.5f, 0.7f, 0.8f, 0.85f, 1.0f};

juce::Image load(const juce::String &name)
{
    int size = 0;
    auto res = name.replaceCharacter('.', '_');
    if (auto *data = BinaryData::getNamedResource(res.toRawUTF8(), size))
        return swtd::soft(juce::ImageFileFormat::loadFrom(data, (size_t)size));
    return {};
}

/* ------------------------------------------------------------------ the lab's age on a knob ---
 * The donors' knobs were photographed new. In the lab they are 40 or 120 years old: the gloss worn dull, the plastic
 * yellowed, grime in the grooves and round the skirt, blotches, a few scratches, rust and verdigris specks on the metal.
 * Made once per strip in the knob's own coordinates (so it turns with the knob), each strip its own (`seed`). */
static float hash2(int x, int y, int s)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffff) / 16777215.0f;
}
static float vnoise(float x, float y, int s)
{
    const int ix = (int)std::floor(x), iy = (int)std::floor(y);
    const float fx = x - (float)ix, fy = y - (float)iy, ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
    const float a = hash2(ix, iy, s), b = hash2(ix + 1, iy, s), c = hash2(ix, iy + 1, s), d = hash2(ix + 1, iy + 1, s);
    return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
}
static float fbm(float x, float y, int s)
{
    return 0.5f * vnoise(x, y, s) + 0.27f * vnoise(x * 2.1f, y * 2.1f, s + 1) + 0.15f * vnoise(x * 4.3f, y * 4.3f, s + 2) + 0.08f * vnoise(x * 8.7f, y * 8.7f, s + 3);
}
struct AgeLayer {   /* per pixel of a frame, in the knob's frame: how much grime, a colour to lay over, how strongly */
    int fs = 0;
    std::vector<float> grime, mark, mr, mg, mb, scratch, hair, dust, smudge;
};
static AgeLayer ageLayer(int fs, int seed)
{
    AgeLayer L;
    L.fs = fs;
    const size_t n = (size_t)(fs * fs);
    L.grime.assign(n, 0.0f), L.mark.assign(n, 0.0f), L.mr.assign(n, 0.0f), L.mg.assign(n, 0.0f), L.mb.assign(n, 0.0f), L.scratch.assign(n, 0.0f);
    L.hair.assign(n, 0.0f), L.dust.assign(n, 0.0f), L.smudge.assign(n, 0.0f);
    juce::Random rnd(seed * 92821 + 7);
    const float sc = 64.0f / (float)fs;   /* (the same wear whatever the strip's size) */
    for (int y = 0; y < fs; y++)
        for (int x = 0; x < fs; x++) {
            const float u = (float)x * sc, v = (float)y * sc;
            const float dx = ((float)x + 0.5f) / (float)fs - 0.5f, dy = ((float)y + 0.5f) / (float)fs - 0.5f, rr = std::sqrt(dx * dx + dy * dy) * 2.0f;
            const size_t i = (size_t)(y * fs + x);
            /* blotches of old grime, more toward the skirt (where fingers don't reach) */
            const float bl = fbm(u * 0.11f, v * 0.11f, seed);
            L.grime[i] = juce::jlimit(0.0f, 1.0f, (bl - 0.42f) * 2.2f) * 0.8f + juce::jlimit(0.0f, 1.0f, (rr - 0.62f) * 2.5f) * 0.5f;
            /* specks: rust (orange-brown) or verdigris (green-grey), in clusters */
            const float cl = fbm(u * 0.06f + 13.0f, v * 0.06f, seed + 7), sp = hash2(x, y, seed + 11);
            if (sp > 0.985f - 0.03f * juce::jlimit(0.0f, 1.0f, (cl - 0.5f) * 3.0f)) {
                const bool rust = hash2(x / 6, y / 6, seed + 3) > 0.35f;
                L.mark[i] = 0.35f + 0.5f * hash2(x, y, seed + 5);
                L.mr[i] = rust ? 0.42f : 0.27f, L.mg[i] = rust ? 0.24f : 0.38f, L.mb[i] = rust ? 0.11f : 0.30f;
            }
        }
    /* hairlines: dozens of fine concentric swirl marks, like years of turning under fingers and rags */
    const int nh = 40 + rnd.nextInt(40);
    for (int k = 0; k < nh; k++) {
        const float rad = (0.08f + 0.36f * rnd.nextFloat()) * (float)fs, a0 = rnd.nextFloat() * 6.2832f, al = 0.15f + 0.7f * rnd.nextFloat();
        const float in = 0.12f + 0.3f * rnd.nextFloat(), drift = (rnd.nextFloat() - 0.5f) * 0.12f * rad;
        for (float a = 0; a < al; a += 0.5f / rad) {
            const float rr2 = rad + drift * a / al;
            const float px = 0.5f * (float)fs + std::cos(a0 + a) * rr2, py = 0.5f * (float)fs + std::sin(a0 + a) * rr2;
            const int ix = (int)px, iy = (int)py;
            if (ix >= 0 && iy >= 0 && ix < fs && iy < fs) {
                const float fade = std::sin(a / al * 3.14159f);
                L.hair[(size_t)(iy * fs + ix)] = juce::jmax(L.hair[(size_t)(iy * fs + ix)], in * fade);
            }
        }
    }
    /* dust: single specks and tiny clumps (they settle in the grooves; the use weights them by the relief) */
    for (int y = 0; y < fs; y++)
        for (int x = 0; x < fs; x++) {
            const float h = hash2(x, y, seed + 41), cl = vnoise((float)x * 0.25f, (float)y * 0.25f, seed + 43);
            if (h > 0.992f - 0.012f * cl)
                L.dust[(size_t)(y * fs + x)] = 0.4f + 0.6f * hash2(x, y, seed + 47);
        }
    /* a thumb's smudge: an oily haze on one side of the cap, soft-edged, with faint ridges */
    {
        const float sx = (0.3f + 0.4f * rnd.nextFloat()) * (float)fs, sy = (0.3f + 0.4f * rnd.nextFloat()) * (float)fs;
        const float sr = (0.14f + 0.1f * rnd.nextFloat()) * (float)fs, st = 0.4f + 0.6f * rnd.nextFloat();
        for (int y = 0; y < fs; y++)
            for (int x = 0; x < fs; x++) {
                const float dx = ((float)x - sx) / sr, dy = ((float)y - sy) / (sr * 0.75f), d = std::sqrt(dx * dx + dy * dy);
                if (d < 1.0f) {
                    const float ridge = 0.6f + 0.4f * std::sin(d * sr * 1.9f);
                    L.smudge[(size_t)(y * fs + x)] = st * (1.0f - d * d) * ridge;
                }
            }
    }
    /* a few deeper scratches: thin lines across the cap */
    const int ns = 1 + rnd.nextInt(3);
    for (int k = 0; k < ns; k++) {
        float x0 = (0.2f + 0.6f * rnd.nextFloat()) * (float)fs, y0 = (0.2f + 0.6f * rnd.nextFloat()) * (float)fs;
        const float ang = rnd.nextFloat() * 6.2832f, len = (0.06f + 0.2f * rnd.nextFloat()) * (float)fs, bright = 0.2f + 0.35f * rnd.nextFloat();
        for (float t = 0; t < len; t += 0.35f) {
            const float bend = std::sin(t / len * 3.0f) * 0.04f * len;
            const int px = (int)(x0 + std::cos(ang) * t - std::sin(ang) * bend), py = (int)(y0 + std::sin(ang) * t + std::cos(ang) * bend);
            if (px >= 0 && py >= 0 && px < fs && py < fs)
                L.scratch[(size_t)(py * fs + px)] = juce::jmax(L.scratch[(size_t)(py * fs + px)], bright * (1.0f - t / len * 0.6f));
        }
    }
    return L;
}

/* a strip of square frames (kept as a JPEG): each frame's round knob cut out with a soft edge; `age` (0: as
   photographed) wears it as above, `sweep` (degrees, end to end) turns the wear with each frame */
juce::Image strip(const juce::Image &rgb, const juce::Image &outline = {}, float age = 0.0f, float sweep = 300.0f, int seed = 1, float lift = 0.2f)
{
    if (!rgb.isValid())
        return {};
    juce::Image out = rgb.convertedToFormat(juce::Image::ARGB);
    const int fs = out.getHeight();
    std::vector<juce::uint8> mask((size_t)(fs * fs));
    if (outline.isValid() && outline.getWidth() == fs && outline.getHeight() == fs) {
        /* the knob's own outline (cap and skirt, cut by tools/donor-art/knobmask.py): no panel round it */
        juce::Image::BitmapData mb(outline, juce::Image::BitmapData::readOnly);
        for (int y = 0; y < fs; y++)
            for (int x = 0; x < fs; x++)
                mask[(size_t)(y * fs + x)] = mb.getPixelColour(x, y).getBrightness() > 0.0f ? (juce::uint8)juce::roundToInt(mb.getPixelColour(x, y).getBrightness() * 255.0f) : 0;
    } else
    for (int y = 0; y < fs; y++)
        for (int x = 0; x < fs; x++) {
            const float dx = (float)x + 0.5f - 0.5f * (float)fs, dy = (float)y + 0.5f - 0.5f * (float)fs;
            float a = juce::jlimit(0.0f, 1.0f, (1.0f - std::sqrt(dx * dx + dy * dy) / (0.5f * (float)fs)) / 0.06f);
            a = a * a * (3.0f - 2.0f * a);
            mask[(size_t)(y * fs + x)] = (juce::uint8)std::lround(a * 255.0f);
        }
    juce::Image::BitmapData bd(out, juce::Image::BitmapData::readWrite);
    const int nf = juce::jmax(1, bd.width / fs), W = bd.width, H = bd.height;
    AgeLayer al;
    std::vector<float> lum, blurS, blurL;
    if (age > 0.0f) {
        al = ageLayer(fs, seed);
        /* the photo's own relief: a pixel darker than its surroundings is a groove (grime settles there), lighter is
           a crown or an edge (fingers polish it, paint chips off it) */
        lum.resize((size_t)(W * H));
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                auto *p = (juce::PixelARGB *)bd.getPixelPointer(x, y);
                lum[(size_t)(y * W + x)] = (0.3f * p->getRed() + 0.59f * p->getGreen() + 0.11f * p->getBlue()) / 255.0f;
            }
        auto boxBlur = [&](int rad) {
            std::vector<double> sat((size_t)((W + 1) * (H + 1)), 0.0);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    sat[(size_t)((y + 1) * (W + 1) + x + 1)] = lum[(size_t)(y * W + x)] + sat[(size_t)(y * (W + 1) + x + 1)] + sat[(size_t)((y + 1) * (W + 1) + x)] - sat[(size_t)(y * (W + 1) + x)];
            std::vector<float> o((size_t)(W * H));
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    const int f0 = (x / fs) * fs, x0 = juce::jmax(f0, x - rad), x1 = juce::jmin(f0 + fs - 1, x + rad), y0 = juce::jmax(0, y - rad), y1 = juce::jmin(H - 1, y + rad);
                    const double sum = sat[(size_t)((y1 + 1) * (W + 1) + x1 + 1)] - sat[(size_t)(y0 * (W + 1) + x1 + 1)] - sat[(size_t)((y1 + 1) * (W + 1) + x0)] + sat[(size_t)(y0 * (W + 1) + x0)];
                    o[(size_t)(y * W + x)] = (float)(sum / (double)((x1 - x0 + 1) * (y1 - y0 + 1)));
                }
            return o;
        };
        blurS = boxBlur(juce::jmax(1, fs / 48));
        blurL = boxBlur(juce::jmax(2, fs / 14));
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            auto *p = (juce::PixelARGB *)bd.getPixelPointer(x, y);
            const juce::uint8 m = mask[(size_t)(y * fs + x % fs)];
            float r = p->getRed() / 255.0f, g = p->getGreen() / 255.0f, b = p->getBlue() / 255.0f;
            if (age > 0.0f && m > 0) {
                /* this pixel in the knob's own frame (turned back by the frame's angle) */
                const int f = x / fs;
                const float ang = -juce::degreesToRadians(sweep) * ((float)f / (float)juce::jmax(1, nf - 1) - 0.5f);
                const float cx = (float)(x % fs) + 0.5f - 0.5f * (float)fs, cy = (float)y + 0.5f - 0.5f * (float)fs;
                const float lxf = cx * std::cos(ang) - cy * std::sin(ang), lyf = cx * std::sin(ang) + cy * std::cos(ang);
                const int lx = juce::jlimit(0, fs - 1, (int)(lxf + 0.5f * (float)fs)), ly = juce::jlimit(0, fs - 1, (int)(lyf + 0.5f * (float)fs));
                const size_t i = (size_t)(ly * fs + lx), j = (size_t)(y * W + x);
                const float rr = std::sqrt(lxf * lxf + lyf * lyf) / (0.5f * (float)fs);
                const float L = lum[j];
                const float cav = juce::jlimit(0.0f, 1.0f, (blurS[j] - L) * 6.0f + (blurL[j] - L) * 1.5f);   /* grooves */
                const float crown = juce::jlimit(0.0f, 1.0f, (L - blurS[j]) * 6.0f);                       /* ridge tops */
                /* old black plastic goes matt and greyish (dust ground into it, the surface oxidised); the deepest
                   blacks lift most, warm */
                {
                    const float dk = (1.0f - L) * (1.0f - L) * lift * age;
                    r += (0.2f - r) * dk, g += (0.185f - g) * dk, b += (0.165f - b) * dk;
                }
                /* bare metal (bright, grey) tarnished: dull mottled patches, a faint warm cast */
                const float mx = juce::jmax(r, juce::jmax(g, b)), mn = juce::jmin(r, juce::jmin(g, b));
                const float metal = juce::jlimit(0.0f, 1.0f, (L - 0.42f) * 3.0f) * juce::jlimit(0.0f, 1.0f, 1.0f - (mx - mn) * 4.0f);
                if (metal > 0.0f) {
                    const float tn = metal * age * (0.1f + 0.22f * fbm((float)lx * 0.09f, (float)ly * 0.09f, seed + 51));
                    r *= 1.0f - tn * 0.9f, g *= 1.0f - tn, b *= 1.0f - tn * 1.25f;
                }
                /* dirt is particles, not a tone: clumpy speckle, only where there is a groove to hold it */
                const float sp = hash2(lx, ly, seed + 21), clump = vnoise((float)lx * 0.45f, (float)ly * 0.45f, seed + 23);
                const float speck = juce::jlimit(0.0f, 1.0f, (clump * 0.8f + sp * 0.5f - 0.55f) * 2.5f);
                const float gr = juce::jlimit(0.0f, 0.75f, (cav * (0.35f + 0.65f * speck) + al.grime[i] * speck * 0.3f) * age);
                r += (0.10f - r) * gr * 0.6f, g += (0.08f - g) * gr * 0.6f, b += (0.05f - b) * gr * 0.6f;
                /* the coat a little faded, the highlights a touch dulled where grime has been */
                const float de = 0.12f * age;
                r += (L - r) * de, g += (L - g) * de, b += (L - b) * de;
                const float hl = L > 0.65f ? (L - 0.65f) * al.grime[i] * 0.5f * age : 0.0f;
                r -= hl, g -= hl, b -= hl;
                /* old lacquer gone faintly amber in patches */
                const float am = juce::jlimit(0.0f, 1.0f, al.grime[i] * 1.2f) * 0.12f * age;
                r += (r * 1.04f - r) * am, g += (g * 0.95f - g) * am, b += (b * 0.8f - b) * am;
                /* an oily thumb smudge: blacks lifted a hair, highlights softened */
                const float sm = al.smudge[i] * (0.16f + 0.2f * metal) * age;
                r += ((0.5f + 0.5f * r) * 0.75f - r) * sm, g += ((0.5f + 0.5f * g) * 0.75f - g) * sm, b += ((0.5f + 0.5f * b) * 0.72f - b) * sm;
                /* ridge tops rubbed bright, only a little */
                const float pol = crown * 0.18f * age;
                r += (0.85f - r) * pol, g += (0.84f - g) * pol, b += (0.8f - b) * pol;
                /* hairline swirl marks catching the light */
                const float hr = al.hair[i] * age * (0.6f + 0.4f * (1.0f - cav));
                {
                    const float tr = metal > 0.3f ? L * 0.6f : 0.8f;   /* (on bare metal a hairline reads darker, on plastic paler) */
                    r += (tr - r) * hr, g += (tr * 0.99f - g) * hr, b += (tr * 0.95f - b) * hr;
                }
                /* the skirt's outer edge chipped in small spots */
                if (rr > 0.84f && rr < 0.93f && m > 250) {
                    const float ch = juce::jlimit(0.0f, 1.0f, (vnoise(std::atan2(lyf, lxf) * 22.0f, rr * 14.0f, seed + 31) - 0.72f) * 5.0f) * age;
                    r += (0.62f - r) * ch * 0.55f, g += (0.6f - g) * ch * 0.55f, b += (0.56f - b) * ch * 0.55f;
                }
                /* rust and verdigris pits */
                const float mk = al.mark[i] * age * 0.7f;
                r += (al.mr[i] * 0.6f - r) * mk, g += (al.mg[i] * 0.6f - g) * mk, b += (al.mb[i] * 0.6f - b) * mk;
                /* deeper scratches: a fine dark cut with a lighter lip */
                const float sc2 = al.scratch[i] * age;
                const float lip = al.scratch[(size_t)(juce::jlimit(0, fs - 1, ly - 1) * fs + lx)] * age;
                r *= 1.0f - sc2 * 0.3f, g *= 1.0f - sc2 * 0.3f, b *= 1.0f - sc2 * 0.3f;
                r += (0.8f - r) * lip * (1.0f - sc2) * 0.35f, g += (0.78f - g) * lip * (1.0f - sc2) * 0.35f, b += (0.74f - b) * lip * (1.0f - sc2) * 0.35f;
                /* dust specks: pale grey, mostly in the grooves and on the skirt */
                const float du = (m > 250 ? 1.0f : 0.0f) * al.dust[i] * age * (0.35f + 0.65f * juce::jmax(cav, juce::jlimit(0.0f, 1.0f, (rr - 0.6f) * 3.0f))) * 0.55f;
                r += (0.66f - r) * du, g += (0.64f - g) * du, b += (0.6f - b) * du;
            }
            if (m < 255) {   /* the outline's soft edge: the photo's background showed through pale; the knob's edge is in shadow */
                const float e = 0.45f + 0.55f * (float)m / 255.0f;
                r *= e, g *= e, b *= e;
            }
            juce::PixelARGB q(255, (juce::uint8)juce::jlimit(0, 255, (int)(r * 255.0f)), (juce::uint8)juce::jlimit(0, 255, (int)(g * 255.0f)),
                              (juce::uint8)juce::jlimit(0, 255, (int)(b * 255.0f)));
            q.multiplyAlpha(m);
            *p = q;
        }
    return out;
}

/* PROBLEM 6 / REEVES knobs drawn the way the REEVES panel draws them (seen from above, as the other donors' knobs
   are), into a strip of `nf` frames like the photographed ones; `mask` gets the knob's outline */
static juce::Image drawnStrip(int fs, int nf, int seed, juce::Image &mask)
{
    const int up = 2, F = fs * up;
    juce::Image out = swtd::picture(juce::Image::RGB, fs * nf, fs, true);
    juce::Image one = swtd::picture(juce::Image::ARGB, F, F, true);
    const bool hq = rvart::isHQ();
    rvart::setHQ(false);   /* (drawn at twice the size and scaled down: the fine rings come clean without HQ's nine samples) */
    /* the knob's cap in its frame as the photo strips hold it (the body fills 0.9 of the place, the cap 0.8) */
    const auto cap = juce::Rectangle<float>((float)F, (float)F).withSizeKeepingCentre((float)F * 0.56f, (float)F * 0.56f);   /* (small in its frame: room for its shadow; drawn 1.37x) */
    for (int f = 0; f < nf; f++) {
        one.clear(one.getBounds());
        {
            juce::Graphics g(one);
            rvart::knobBody(g, cap, seed, rvart::BLACK);
            rvart::knobPointer(g, cap, (float)f / (float)(nf - 1), 2.4f / juce::MathConstants<float>::pi, rvart::BLACK, seed);
        }
        auto small = one.rescaled(fs, fs, juce::Graphics::highResamplingQuality);
        if (f == 0) {
            mask = swtd::picture(juce::Image::RGB, fs, fs, true);
            juce::Image::BitmapData sb(small, juce::Image::BitmapData::readOnly), mb(mask, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < fs; y++)
                for (int x = 0; x < fs; x++) {
                    const auto a = sb.getPixelColour(x, y).getAlpha();
                    mb.setPixelColour(x, y, juce::Colour(a, a, a));
                }
        }
        juce::Graphics go(out);
        go.drawImageAt(small, f * fs, 0);
    }
    rvart::setHQ(hq);
    return out;
}

struct Store {
    struct Art {
        bool loaded = false;
        juce::Image surf, big, k[4];
        int nk = 0;
        bool cut = false;            /* (its knobs cut out to their outline: they need their own shadow)*/
        float cutScale = 1.0f, cutDy = 0.0f, drawScale = 1.0f;   /* (and fill their place: how much bigger, how far down) */
        juce::Colour mean{0xff2a2c2f};
    } art[NART];
    juce::Image grime, skins[18];
    juce::Colour skinMeans[18];
    bool grimeLoaded = false, skinLoaded[18] = {};
    std::mutex lock;

    Art &get(int id)
    {
        std::lock_guard<std::mutex> l(lock);
        auto &a = art[juce::jlimit(0, NART - 1, id)];
        if (!a.loaded) {
            a.loaded = true;
            juce::String n = NAME[juce::jlimit(0, NART - 1, id)];
            a.surf = load(n + "_surf.jpg").convertedToFormat(juce::Image::RGB);
            juce::String kn = KNOBS[juce::jlimit(0, NART - 1, id)];
            const float age = AGE[juce::jlimit(0, NART - 1, id)], sw = SWEEP[juce::jlimit(0, NART - 1, id)];
            a.big = strip(load(kn + "_big.jpg"), load(kn + "_big_mask.png"), age, sw, id * 31 + 101, 0.15f);
            if (auto mk = load(kn + "_k0_mask.png"); mk.isValid()) {
                a.cut = true;
                /* the knob's extent in its frame (from its outline): made to fill its place, centred */
                juce::Image::BitmapData mb(mk, juce::Image::BitmapData::readOnly);
                int y0 = mk.getHeight(), y1 = 0;
                for (int y = 0; y < mk.getHeight(); y++)
                    for (int x = 0; x < mk.getWidth(); x++)
                        if (mb.getPixelColour(x, y).getBrightness() > 0.5f)
                            y0 = juce::jmin(y0, y), y1 = juce::jmax(y1, y);
                const float fs = (float)mk.getHeight(), hgt = (float)(y1 - y0 + 1) / fs, mid = ((float)(y0 + y1 + 1) * 0.5f) / fs;
                if (hgt > 0.2f) {
                    a.cutScale = juce::jlimit(1.0f, 1.6f, 0.94f / hgt);
                    a.cutDy = (0.5f - mid) * a.cutScale;
                }
            }
            if (kn == "P6") {   /* (PROBLEM 6's photographed knobs were shot from the side: drawn from above instead) */
                a.big = {};
                a.cut = false;
                a.drawScale = 1.37f;
                for (int i = 0; i < 3; i++) {
                    juce::Image mk;
                    auto im = drawnStrip(128, 33, id * 17 + i * 5 + 3, mk);
                    a.k[a.nk++] = strip(im, mk, age, sw, id * 31 + i * 7 + 3, 0.2f);
                }
            } else
            for (int i = 0; i < 4; i++)
                if (auto im = load(kn + "_k" + juce::String(i) + ".jpg"); im.isValid())
                    a.k[a.nk++] = strip(im, load(kn + "_k" + juce::String(i) + "_mask.png"), age, sw, id * 31 + i * 7 + 3, kn == "K37" ? 0.42f : 0.2f);   /* (KONSEQUENT's small knobs photographed near-black: lifted to sit with its big one) */
            if (a.surf.isValid()) {
                juce::Image::BitmapData bd(a.surf, juce::Image::BitmapData::readOnly);
                double r = 0, g = 0, b = 0;
                int n2 = 0;
                for (int y = 0; y < bd.height; y += 7)
                    for (int x = 0; x < bd.width; x += 7, n2++) {
                        auto c = bd.getPixelColour(x, y);
                        r += c.getRed(), g += c.getGreen(), b += c.getBlue();
                    }
                a.mean = juce::Colour((juce::uint8)(r / n2), (juce::uint8)(g / n2), (juce::uint8)(b / n2));
            }
        }
        return a;
    }
    const juce::Image &skin(int idx, juce::Colour &mean)
    {
        std::lock_guard<std::mutex> l(lock);
        const int k = juce::jlimit(0, 17, idx + 2);
        if (!skinLoaded[k]) {
            skinLoaded[k] = true;
            juce::String n = idx == -1 ? "HEADER.jpg" : idx == -2 ? "CHASSIS.jpg" : "M" + juce::String(idx) + ".jpg";
            skins[k] = load(n).convertedToFormat(juce::Image::RGB);
            if (skins[k].isValid()) {
                juce::Image::BitmapData bd(skins[k], juce::Image::BitmapData::readOnly);
                double r = 0, g = 0, b = 0;
                int n2 = 0;
                for (int y = 0; y < bd.height; y += 5)
                    for (int x = 0; x < bd.width; x += 5, n2++) {
                        auto c = bd.getPixelColour(x, y);
                        r += c.getRed(), g += c.getGreen(), b += c.getBlue();
                    }
                skinMeans[k] = juce::Colour((juce::uint8)(r / n2), (juce::uint8)(g / n2), (juce::uint8)(b / n2));
            }
        }
        mean = skinMeans[k];
        return skins[k];
    }
    const juce::Image &grimeMap()
    {
        std::lock_guard<std::mutex> l(lock);
        if (!grimeLoaded) {
            grimeLoaded = true;
            grime = load("grime.png").convertedToFormat(juce::Image::RGB);
        }
        return grime;
    }
};

} // namespace

juce::Image skin(int idx, juce::Rectangle<float> src, int w, int h, int donor, float scale)
{
    juce::SharedResourcePointer<Store> st;
    juce::Colour mean;
    const auto &full = st->skin(idx, mean);
    juce::Image out = swtd::picture(juce::Image::RGB, juce::jmax(1, w), juce::jmax(1, h), true);
    if (!full.isValid())
        return out;
    auto s = src.isEmpty() ? full.getBounds().toFloat() : (src * 2.0f).getIntersection(full.getBounds().toFloat());
    juce::Graphics g(out);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(full, 0, 0, out.getWidth(), out.getHeight(), (int)s.getX(), (int)s.getY(), (int)s.getWidth(), (int)s.getHeight());
    if (donor < 0 || donor >= NART)
        return out;
    /* the donor's own plate set into the lab's: its colour and texture (calmed, faded), under the picture's dirt,
     * scratches and shading; the frame, the rust and the bolts stay the picture's */
    auto &a = st->get(donor);
    if (!a.surf.isValid())
        return out;
    const int W = out.getWidth(), H = out.getHeight();
    auto luma = swtd::picture(juce::Image::SingleChannel, W, H, false);
    {
        juce::Image::BitmapData ob(out, juce::Image::BitmapData::readOnly), lb(luma, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                const auto *p = ob.getPixelPointer(x, y);
                *lb.getPixelPointer(x, y) = (juce::uint8)((p[0] * 29 + p[1] * 150 + p[2] * 77) >> 8);
            }
    }
    /* the picture's light and shade: its brightness blurred wide (down and up again) */
    const float k = 20.0f * scale;
    auto lo = luma.rescaled(juce::jmax(2, (int)(W / k)), juce::jmax(2, (int)(H / k)), juce::Graphics::highResamplingQuality)
                  .rescaled(W, H, juce::Graphics::highResamplingQuality);
    juce::Image::BitmapData ob(out, juce::Image::BitmapData::readWrite), lb(luma, juce::Image::BitmapData::readOnly),
        bb(lo, juce::Image::BitmapData::readOnly), sb(a.surf, juce::Image::BitmapData::readOnly);
    double cm = 0;
    int cn = 0;
    for (int y = H / 4; y < 3 * H / 4; y += 3)
        for (int x = W / 4; x < 3 * W / 4; x += 3, cn++)
            cm += *bb.getPixelPointer(x, y);
    const float centre = (float)juce::jmax(4.0, cm / juce::jmax(1, cn));
    const float mr = a.mean.getFloatRed(), mg = a.mean.getFloatGreen(), mb = a.mean.getFloatBlue();
    const float frame = 10.0f * scale, feather = 3.0f * scale, step = 2.0f / scale;
    const int tw = a.surf.getWidth(), th = a.surf.getHeight();
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const float e = (float)juce::jmin(juce::jmin(x, W - 1 - x), juce::jmin(y, H - 1 - y));
            float in = juce::jlimit(0.0f, 1.0f, (e - frame + feather) / (2.0f * feather));
            if (in <= 0.0f)
                continue;
            in = in * in * (3.0f - 2.0f * in);
            auto *p = ob.getPixelPointer(x, y);         /* (BGR in memory) */
            const float B = p[0] / 255.0f, G = p[1] / 255.0f, R = p[2] / 255.0f;
            /* rust stays: warm, saturated */
            const float mx = juce::jmax(R, G, B), mn = juce::jmin(R, G, B), sat = mx > 0.0f ? (mx - mn) / mx : 0.0f;
            const float rust = (R > G && G > B * 0.9f && sat > 0.38f && R > 0.12f) ? juce::jlimit(0.0f, 1.0f, (sat - 0.38f) * 4.0f) : 0.0f;
            const float L = *lb.getPixelPointer(x, y) / 255.0f, Llo = juce::jmax(0.02f, *bb.getPixelPointer(x, y) / 255.0f);
            const float det = std::pow(juce::jlimit(0.25f, 2.0f, L / Llo), 0.85f);
            const float v = juce::jlimit(0.3f, 1.35f, Llo * 255.0f / centre);
            const auto *t = sb.getPixelPointer(((int)(x * step) % tw + tw) % tw, ((int)(y * step) % th + th) % th);
            float tr = t[2] / 255.0f, tg = t[1] / 255.0f, tb = t[0] / 255.0f;
            tr = mr + (tr - mr) * 0.6f, tg = mg + (tg - mg) * 0.6f, tb = mb + (tb - mb) * 0.6f;   /* its texture, calmer */
            const float gy = tr * 0.299f + tg * 0.587f + tb * 0.114f;                                /* its paint, faded */
            tr = tr * 0.72f + gy * 0.28f, tg = tg * 0.72f + gy * 0.28f, tb = tb * 0.72f + gy * 0.28f;
            const float f = det * v * 0.6f, m = in * (1.0f - 0.75f * rust);
            p[2] = (juce::uint8)juce::jlimit(0.0f, 255.0f, (R * (1.0f - m) + tr * f * m) * 255.0f);
            p[1] = (juce::uint8)juce::jlimit(0.0f, 255.0f, (G * (1.0f - m) + tg * f * m) * 255.0f);
            p[0] = (juce::uint8)juce::jlimit(0.0f, 255.0f, (B * (1.0f - m) + tb * f * m) * 255.0f);
        }
    return out;
}

bool ownColour(int id) { return id >= 0 && id < NART && id != LAB && id != PCB; }

juce::Colour skinMean(int idx)
{
    juce::SharedResourcePointer<Store> st;
    juce::Colour mean;
    st->skin(idx, mean);
    return mean;
}

Keep::Keep() : holder(std::make_shared<juce::SharedResourcePointer<Store>>()) {}
Keep::~Keep() = default;

bool hasKnobs(int id)
{
    juce::SharedResourcePointer<Store> st;
    return st->get(id).nk > 0;
}

juce::Colour meanColour(int id)
{
    juce::SharedResourcePointer<Store> st;
    return st->get(id).mean;
}

juce::Colour lampColour() { return juce::Colour(0xffd8ff9a); }   /* (the lab lamp: warm, with a green cast) */

static float lampK = 0.0f;
void lampOnNextKnob(float k) { lampK = k; }

bool drawKnob(juce::Graphics &g, juce::Rectangle<float> r, float v, int id, int variant, bool big, float twist)
{
    juce::SharedResourcePointer<Store> st;
    auto &a = st->get(id);
    if (a.nk == 0)
        return false;
    const juce::Image &strip = big && a.big.isValid() ? a.big : a.k[(variant % a.nk + a.nk) % a.nk];
    const int fs = strip.getHeight(), n = juce::jmax(1, strip.getWidth() / fs);
    const float fpos = juce::jlimit(0.0f, 1.0f, v) * (float)(n - 1);
    const int i = juce::jlimit(0, n - 1, (int)std::lround(fpos));
    const float step = juce::degreesToRadians(SWEEP[juce::jlimit(0, NART - 1, id)]) / (float)(n - 1);
    const float rot = (fpos - (float)i) * step + twist;
    auto frame = strip.getClippedImage({i * fs, 0, fs, fs});
    float s = r.getWidth() / (float)fs * a.drawScale;
    if (a.cut) {
        /* a cut-out knob fills its place: its frame holds room round it (cap near the top, the foot low) */
        s *= a.cutScale;
        r = r.translated(0.0f, r.getHeight() * a.cutDy);
    }
    juce::Graphics::ScopedSaveState ss(g);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (a.cut) {
        /* a knob cut to its outline throws its own soft shadow down and to the right, onto whatever plate it sits on */
        for (int k = 0; k < 4; k++) {
            const float o = r.getWidth() * (0.025f + 0.02f * (float)k);
            g.setColour(juce::Colours::black.withAlpha(0.22f));
            g.drawImageTransformed(frame, juce::AffineTransform::translation(-0.5f * (float)fs, -0.5f * (float)fs).rotated(rot).scaled(s * (1.0f + 0.02f * (float)k))
                                              .translated(r.getCentreX() + o * 0.6f, r.getCentreY() + o), true);
        }
    }
    g.setOpacity(1.0f);
    const auto tf = juce::AffineTransform::translation(-0.5f * (float)fs, -0.5f * (float)fs).rotated(rot).scaled(s).translated(r.getCentreX(), r.getCentreY());
    g.drawImageTransformed(frame, tf);
    if (AGE[juce::jlimit(0, NART - 1, id)] > 0.5f) {
        /* each knob its own years: a little darker, browner or greyer than its neighbour (by where it sits) */
        juce::Random kr((juce::int64)(r.getCentreX() * 13.0f + r.getCentreY() * 71.0f + (float)variant * 7.0f));
        const float k = kr.nextFloat();
        const juce::Colour tint = k < 0.4f ? juce::Colour(0xff2a1d10) : k < 0.75f ? juce::Colour(0xff111214) : juce::Colour(0xff3a3218);
        g.setColour(tint.withAlpha(0.06f + 0.16f * kr.nextFloat()));
        g.drawImageTransformed(frame, tf, true);
    }
    if (lampK > 0.0f) {
        /* the lab lamp on the knob: from the top left, its green-warm light (strongest on the side facing it) */
        juce::ColourGradient lg(lampColour().withAlpha(0.20f * lampK), r.getX(), r.getY(), lampColour().withAlpha(0.0f), r.getCentreX() + r.getWidth() * 0.1f,
                                r.getCentreY() + r.getHeight() * 0.1f, false);
        g.setGradientFill(lg);
        g.drawImageTransformed(frame, tf, true);
    }
    return true;
}

juce::Image material(int id, juce::Rectangle<float> r, juce::Rectangle<float> panel, float scale, int seed, float wear)
{
    juce::SharedResourcePointer<Store> st;
    auto &a = st->get(id);
    const auto &gm = st->grimeMap();
    const int W = juce::jmax(1, (int)std::ceil(r.getWidth() * scale)), H = juce::jmax(1, (int)std::ceil(r.getHeight() * scale));
    juce::Image out = swtd::picture(juce::Image::RGB, W, H, false);
    juce::Random rnd(seed * 7919 + 17);
    const int ox = rnd.nextInt(4096), oy = rnd.nextInt(4096), gx = rnd.nextInt(1024), gy = rnd.nextInt(1024);
    juce::Image::BitmapData ob(out, juce::Image::BitmapData::writeOnly);
    const bool hasSurf = a.surf.isValid(), hasGrime = gm.isValid();
    std::unique_ptr<juce::Image::BitmapData> sb, gb;
    if (hasSurf)
        sb = std::make_unique<juce::Image::BitmapData>(a.surf, juce::Image::BitmapData::readOnly);
    if (hasGrime)
        gb = std::make_unique<juce::Image::BitmapData>(gm, juce::Image::BitmapData::readOnly);
    const int SW = hasSurf ? sb->width : 1, SH = hasSurf ? sb->height : 1;
    const int GW = hasGrime ? gb->width : 1, GH = hasGrime ? gb->height : 1;
    const float rw = r.getWidth(), rh = r.getHeight();
    /* grime sampled smoothly (one texel per logical pixel) */
    auto grime = [&](float u, float v, float out3[3]) {
        if (!hasGrime) {
            out3[0] = out3[1] = out3[2] = 0.0f;
            return;
        }
        float fu = u - std::floor(u), fv = v - std::floor(v);
        int x0 = ((int)std::floor(u) % GW + GW) % GW, y0 = ((int)std::floor(v) % GH + GH) % GH;
        int x1 = (x0 + 1) % GW, y1 = (y0 + 1) % GH;
        const juce::uint8 *p00 = gb->getPixelPointer(x0, y0), *p10 = gb->getPixelPointer(x1, y0), *p01 = gb->getPixelPointer(x0, y1),
                          *p11 = gb->getPixelPointer(x1, y1);
        /* RGB images keep their bytes as B, G, R */
        for (int c = 0; c < 3; c++) {
            int k = 2 - c;
            float t = (p00[k] * (1 - fu) + p10[k] * fu) * (1 - fv) + (p01[k] * (1 - fu) + p11[k] * fu) * fv;
            out3[c] = t / 255.0f;
        }
    };
    const float PW = panel.getWidth(), PH = panel.getHeight();
    auto rows = [&](int y0, int y1) {
    for (int y = y0; y < y1; y++) {
        const float ly = ((float)y + 0.5f) / scale;
        juce::uint8 *row = ob.getLinePointer(y);
        for (int x = 0; x < W; x++) {
            const float lx = ((float)x + 0.5f) / scale;
            float c[3];
            if (hasSurf) {
                const float dens = id == PCB ? 1.0f : 2.0f;   /* (the board's parts are drawn life-size) */
                int sx = ((int)(lx * dens) + ox) % SW, sy = ((int)(ly * dens) + oy) % SH;
                const juce::uint8 *p = sb->getPixelPointer(sx, sy);
                c[0] = p[2], c[1] = p[1], c[2] = p[0];
            } else {
                c[0] = 44, c[1] = 46, c[2] = 49;
            }
            /* the lamp, up left of the panel, over everything */
            const float px = r.getX() + lx, py = r.getY() + ly;
            const float du = (px - 0.22f * PW) / (0.75f * PW), dv = (py + 0.10f * PH) / (0.85f * PH);
            const float lamp = 1.0f + 0.13f * std::exp(-(du * du + dv * dv)) - 0.10f * py / PH;
            /* edges and corners gather the dirt */
            const float dx = juce::jmin(lx, rw - lx), dy = juce::jmin(ly, rh - ly);
            const float edge = std::exp(-juce::jmin(dx, dy) / 20.0f), corner = std::exp(-std::sqrt(dx * dx + dy * dy) / 38.0f);
            float G[3];
            grime(lx + (float)gx, ly + (float)gy, G);
            const float gr = juce::jlimit(0.0f, 1.3f, G[0] * (0.45f + 1.3f * edge + 0.9f * corner)) * wear;
            const float rust = G[2] * (0.12f + 1.1f * edge + 0.6f * corner) * wear;
            const float scr = G[1] * (1.0f - 0.6f * juce::jmin(1.0f, gr)) * wear;
            static const float GC[3] = {20, 18, 15}, RC[3] = {78, 46, 26};
            const float ga = juce::jlimit(0.0f, 0.85f, 0.62f * gr), ra = juce::jlimit(0.0f, 0.6f, 0.45f * rust);
            {                                        /* paint ages: a little of its colour gone, a little yellow */
                const float y = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
                const float age = (id == SOL || id == SOX) ? 0.3f : 0.16f;   /* (SOLARIUM's enamel has faded most) */
                for (int k = 0; k < 3; k++)
                    c[k] = c[k] * (1.0f - age) + y * age;
                c[0] *= 1.02f, c[2] *= 0.96f;
            }
            for (int k = 0; k < 3; k++) {
                float v = c[k] * lamp;
                v = v * (1.0f - ga) + GC[k] * ga;
                v = v * (1.0f - ra) + RC[k] * ra;
                v += scr * (88.0f + 8.0f * (float)k) * (0.5f + (lamp - 1.0f) * 2.0f);
                v *= 1.0f + 0.10f * (0.35f - G[0]);   /* cleaner patches rubbed brighter */
                c[k] = v;
            }
            juce::uint8 *o = row + x * ob.pixelStride;
            o[2] = (juce::uint8)juce::jlimit(0, 255, (int)c[0]);
            o[1] = (juce::uint8)juce::jlimit(0, 255, (int)c[1]);
            o[0] = (juce::uint8)juce::jlimit(0, 255, (int)c[2]);
        }
    }
    };
    /* all cores: a part is a few million pixels at a large window */
    const int n = juce::jlimit(1, 8, (int)std::thread::hardware_concurrency());
    std::vector<std::thread> pool;
    for (int t = 1; t < n; t++)
        pool.emplace_back(rows, H * t / n, H * (t + 1) / n);
    rows(0, H / n);
    for (auto &th : pool)
        th.join();
    return out;
}
} // namespace dart
