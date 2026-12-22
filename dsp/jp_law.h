/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (YR-1998) */
/* The knobs' laws: what a knob at 0..1 (0..127 on the panel) does, in seconds, hertz, semitones and Q.
 *
 * The figures are measurements of the original's own firmware, published by Kris Bishop (JT-8000 / JT-80x0,
 * github.com/bk40-home/M-vance) and by Adam Szabo ("How to Emulate the Super Saw", KTH 2010). Only the measured facts are
 * used, read off at a few knob positions and joined by our own curves; the code is ours. */
#pragma once
#include <math.h>

typedef struct { float k, y; } jp_knot_t;       /* knob (0..127), value */

/* between two knots: a straight line in the value's logarithm (y > 0) */
static inline float jp_knots_log(const jp_knot_t *t, int n, float k)
{
    int i = 0;
    if (k <= t[0].k) return t[0].y;
    if (k >= t[n - 1].k) return t[n - 1].y;
    while (k > t[i + 1].k) i++;
    return t[i].y * powf(t[i + 1].y / t[i].y, (k - t[i].k) / (t[i + 1].k - t[i].k));
}

/* the envelopes: one time constant for attack, decay, release and LFO 1's fade. Attack heads for 1.25 and stops at 1
 * (there after 1.61 of these), decay and release are plain exponentials */
#define JP_ENV_TARGET 1.25f
static const jp_knot_t JP_TAU[] = {
    { 0, 0.001f }, { 4, 0.002f }, { 9, 0.003f }, { 10, 0.0125f }, { 16, 0.0196f }, { 24, 0.0337f }, { 32, 0.0578f }, { 40, 0.0915f },
    { 48, 0.146f }, { 56, 0.233f }, { 64, 0.314f }, { 72, 0.424f }, { 80, 0.579f }, { 88, 0.791f }, { 96, 1.20f },
    { 104, 1.73f }, { 112, 2.61f },
    { 116, 2.98f }, { 117, 7.85f }, { 127, 15.1f } };
static inline float jp_tau(float u) { return jp_knots_log(JP_TAU, (int)(sizeof JP_TAU / sizeof JP_TAU[0]), u * 127.0f); }

/* the LFOs' rates: LFO 1 exponential in two halves, LFO 2 from 0.8 Hz up, steep at the very top */
static inline float jp_lfo1_hz(float u)
{
    float k = u * 127.0f;
    return k < 64.0f ? 0.049f * powf(3.226f / 0.049f, k / 64.0f) : 3.226f * powf(25.15f / 3.226f, (k - 64.0f) / 63.0f);
}
static inline float jp_lfo2_hz(float u)
{
    float k = u * 127.0f;
    return k < 126.0f ? 0.781f * powf(24.14f / 0.781f, k / 126.0f) : 24.14f * powf(50.0f / 24.14f, k - 126.0f);
}

/* a modulation depth (-1..1): fine around the middle, full at the ends. LFO to pitch: x 24 semitones; the pitch envelope
 * x 48; LFO to the cutoff x 2 octaves; the filter's envelope x JP_FENV_OCT; LFO to the amp x 1 */
static inline float jp_depth(float b)
{
    float a = fabsf(b), r = a * (1.137f - 0.137f * a);
    return b < 0 ? -r * r : r * r;
}
#define JP_LFO_ST 24.0f
#define JP_PENV_ST 48.0f
#define JP_STEPS_OCT 11.959f                     /* cutoff knob steps to the octave */
#define JP_FENV_OCT (124.0f / JP_STEPS_OCT)      /* the filter envelope at full depth: 124 of those steps */

/* the cutoff: 13.5 Hz .. 21 kHz, an octave every 11.96 steps (550 Hz in the middle) */
static inline float jp_cut_oct(float u) { return (u * 127.0f - 64.0f) / JP_STEPS_OCT; }   /* octaves around 550 Hz */
#define JP_CUT_MID 550.0f
#define JP_CUT_HB_MAX 12403.0f                   /* the high- and band-pass stop here */

/* the resonance: one section's Q */
static const jp_knot_t JP_Q[] = {
    { 0, 1.04f }, { 32, 1.52f }, { 48, 2.25f }, { 64, 3.33f }, { 80, 6.58f }, { 96, 13.0f }, { 104, 25.8f },
    { 112, 57.2f }, { 116, 76.1f }, { 120, 150.0f }, { 127, 587.0f } };
#define JP_Q0 1.04f
static inline float jp_q(float u) { return jp_knots_log(JP_Q, (int)(sizeof JP_Q / sizeof JP_Q[0]), u * 127.0f); }

/* the noise oscillator's own resonant low-pass */
static inline float jp_noise_hz(float c) { return 14400.0f * exp2f((c - 1.0f) * 127.0f / 10.6f); }
static const jp_knot_t JP_NOISE_Q[] = { { 0, 1.04f }, { 64, 10.0f }, { 127, 250.0f } };
static inline float jp_noise_q(float c) { return jp_knots_log(JP_NOISE_Q, 3, c * 127.0f); }

/* the inverse of a rising law, for sounds saved before it (jp_upgrade_values) */
static inline float jp_law_inv(float (*f)(float), float y)
{
    float a = 0.0f, b = 1.0f;
    for (int i = 0; i < 24; i++) { float m = 0.5f * (a + b); if (f(m) < y) a = m; else b = m; }
    return 0.5f * (a + b);
}
