/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "ColDrone.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdint.h>
#include <vector>

/* COLLAPSE's engine, its tables and patterns: all in a namespace of their own */
namespace colx
{
#include "col_engine.h"
#include "tables.inc"
#include "patterns.inc"
#include "core/CollapseCore.h"
#include "Resampler.h"
} // namespace colx

namespace fk
{
struct ColDrone::Impl {
    static constexpr int BLOCK = 64;
    std::unique_ptr<colx::collapse::Core> core;
    colx::collapse::Resampler rs;
    colx::pattern_t pat{}, base{};
    std::vector<float> bl, br;
    int64_t rendered = 0;
    double pos = 0.0;
    bool running = false;
};

ColDrone::ColDrone() : d(std::make_unique<Impl>())
{
    d->core = std::make_unique<colx::collapse::Core>();
    d->core->eng_init();
    d->core->eng_aa(true);
    d->core->eng_guard(true);
    d->bl.assign(Impl::BLOCK, 0.0f);
    d->br.assign(Impl::BLOCK, 0.0f);
    program(0);
}
ColDrone::~ColDrone() = default;

int ColDrone::count() { return NPATTERNS; }
const char *ColDrone::name(int i) { return colx::FACTORY[((i % NPATTERNS) + NPATTERNS) % NPATTERNS].name; }

void ColDrone::prepare(double sampleRate)
{
    d->rs.prepare(sampleRate, 2);
    d->rendered = 0;
    d->pos = 0.0;
}

void ColDrone::program(int i)
{
    colx::factory_load(((i % NPATTERNS) + NPATTERNS) % NPATTERNS, &d->base);
    colx::plugin_voicing(&d->base);
    d->pat = d->base;
    d->core->eng_bind(&d->pat);
}

void ColDrone::set(bool run, float pitchSemis, float tone, float motion, double bpm)
{
    auto &p = d->pat;
    auto c127 = [](float v) { return (uint8_t)std::lround(std::min(127.0f, std::max(0.0f, v))); };
    p.pitch = c127(64.0f + pitchSemis * 63.0f / 12.0f);
    p.mass = c127((float)d->base.mass + (tone - 0.5f) * 180.0f);
    if (bpm > 0.0)
        p.bpm = c127((float)std::min(187.0, std::max(60.0, bpm)));
    /* MUTATE: from intact (MOTION left of centre: as set) to eaten, glass, scattered and swarming */
    const float u = std::max(0.0f, (motion - 0.25f) / 0.75f);
    d->core->eng_mutate(colx::MU_ERODE, (int)(u * 80.0f));
    d->core->eng_mutate(colx::MU_MORPH, (int)(u * 96.0f));
    d->core->eng_mutate(colx::MU_ENTANGLE, (int)(u > 0.5f ? (u - 0.5f) * 2.0f * 64.0f : 0.0f));
    d->core->eng_mutate(colx::MU_RIPPLE, (int)(u * 120.0f));
    if (run != d->running) {
        d->core->eng_play(run ? 1 : 0);
        d->running = run;
    }
}

void ColDrone::render(float *L, float *R, int n)
{
    auto &x = *d;
    const double r = x.rs.step();
    for (int i = 0; i < n; i++) {
        while (x.rendered < colx::collapse::Resampler::needed(x.pos)) {
            x.core->eng_render(x.bl.data(), x.br.data(), nullptr, Impl::BLOCK, 1.0f);
            int done = 0;
            while (done < Impl::BLOCK) {
                const int m = std::min(Impl::BLOCK - done, colx::collapse::Resampler::room(x.rendered + done));
                std::memcpy(x.rs.writePtr(0, x.rendered + done), x.bl.data() + done, sizeof(float) * (size_t)m);
                std::memcpy(x.rs.writePtr(1, x.rendered + done), x.br.data() + done, sizeof(float) * (size_t)m);
                done += m;
            }
            x.rendered += Impl::BLOCK;
        }
        L[i] = x.rs.read(0, x.pos);
        R[i] = x.rs.read(1, x.pos);
        x.pos += r;
    }
}

void ColDrone::allOff()
{
    d->core->eng_play(0);
    d->running = false;
    d->core->eng_panic();
}
} // namespace fk
