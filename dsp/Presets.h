/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FR4NKY) */
/* FR4NKY's factory monsters: each a set of parameters changed from the defaults (Params.cpp), plain values. */
#pragma once
#include "Params.h"

namespace fk
{
struct Preset {
    const char *name;
    float v[NP];
};
int presetCount();
const Preset &preset(int i);
} // namespace fk
