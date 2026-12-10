/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The factory patches (made by tools/make_presets.py). */
#pragma once
#include "jp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name, *category; } jp_preset_t;
extern const jp_preset_t JP_PRESETS[];
extern const int JP_NPRESETS;                 /* INIT PATCH + three SIGNATURE sounds */
extern const jp_preset_t JP_LEGACY[];                /* the old bank (Legacy folder, MPC, tests) */
extern const int JP_NLEGACY;
void jp_legacy_values(int i, float *v);
void jp_preset_values(int i, float *v);   /* all JP_NPARAM values of patch i (INIT's for what it does not set) */

#ifdef __cplusplus
}
#endif
