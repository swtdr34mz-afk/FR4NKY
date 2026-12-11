/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
#include "ShimmerRoom.h"
#include "schallraum.h"

namespace fk
{
ShimmerRoom::ShimmerRoom()
{
    e = sr_new(48000.0f);
    for (int p = 0; p < SR_NPARAM; p++)
        sr_param(e, p, sr_param_info(p)->def);
    sr_param(e, P_MIX, 1.0f);            /* (wet alone: the slot mixes) */
    sr_param(e, P_ROOM, 0.7f);
    sr_param(e, P_SHIM_PITCH, (float)SP_OCT);
}
ShimmerRoom::~ShimmerRoom() { sr_free(e); }
void ShimmerRoom::prepare(double sampleRate)
{
    sr_set_rate(e, (float)sampleRate);
    sr_reset(e);
}
void ShimmerRoom::clear() { sr_reset(e); }
void ShimmerRoom::set(float decay, float shimmer, float pre)
{
    sr_param(e, P_DECAY, decay);
    sr_param(e, P_SHIMMER, shimmer);
    sr_param(e, P_PREDELAY, pre * 0.6f);
}
void ShimmerRoom::process(const float *L, const float *R, float *wl, float *wr, int n) { sr_process(e, L, R, wl, wr, n); }
} // namespace fk
