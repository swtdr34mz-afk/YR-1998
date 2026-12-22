/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The effects, one after the other as on the JP-8080: TONE (bass, treble), MULTI-FX (super chorus slow / mid / fast /
 * clear, flanger slow / deep / fast, deep phasing, jet phasing, twisting, freeze phase 1 / 2, distortion), DELAY
 * (panning L>R, R>L, short, long; mono short, long). Each reads its parameters straight from the patch's. */
#pragma once

typedef struct {
    float sr;
    /* tone */
    float tz[4][2];              /* its four one-pole sections, left and right: input and output before */
    /* multi-fx: one mono line, read twice around a centre */
    float *md; int mdn, mdw;
    float mph, mfb, mhp[2], dlp[2];
    float mix_s;                 /* (the multi-fx's level, smoothed) */
    int last_type;
    /* delay */
    float *dl[2]; int dln, dlw;
    float dtime, ddip, dlpf[2], dmix_s;
} jp_fx_t;

int jp_fx_init(jp_fx_t *f, float sr);              /* 0: no memory */
void jp_fx_free(jp_fx_t *f);
void jp_fx_clear(jp_fx_t *f);
/* pv: the patch's parameters; bpm the tempo (synced delay); l, r in place */
void jp_fx_run(jp_fx_t *f, const float *pv, float bpm, float *l, float *r, int n);
