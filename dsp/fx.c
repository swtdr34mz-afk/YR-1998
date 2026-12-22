/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
#include "fx.h"
#include "jp.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../common/swtd_delay.h"

#define TWO_PI 6.28318530718f
#define PI_F 3.14159265359f

static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float tanh_s(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

int jp_fx_init(jp_fx_t *f, float sr)
{
    memset(f, 0, sizeof *f);
    f->sr = sr;
    f->mdn = 1;
    while (f->mdn < (int)(sr * 0.08f)) f->mdn <<= 1;
    f->dln = (int)(sr * 2.6f);
    f->md = (float *)calloc((size_t)f->mdn, sizeof(float));
    if (!f->md) return 0;
    for (int c = 0; c < 2; c++) {
        f->dl[c] = (float *)calloc((size_t)f->dln, sizeof(float));
        if (!f->dl[c]) { jp_fx_free(f); return 0; }
    }
    f->last_type = -1;
    f->dtime = -1.0f; f->ddip = 1.0f;
    return 1;
}

void jp_fx_free(jp_fx_t *f)
{
    for (int c = 0; c < 2; c++) { free(f->dl[c]); f->dl[c] = 0; }
    free(f->md); f->md = 0;
}

void jp_fx_clear(jp_fx_t *f)
{
    if (f->md) memset(f->md, 0, sizeof(float) * (size_t)f->mdn);
    for (int c = 0; c < 2; c++) {
        if (f->dl[c]) memset(f->dl[c], 0, sizeof(float) * (size_t)f->dln);
        f->mhp[c] = f->dlp[c] = f->dlpf[c] = 0;
    }
    f->mfb = 0;
    memset(f->tz, 0, sizeof f->tz);
}

/* ---------------------------------------------------------------------------------- the tone --- */
/* first-order shelves, as broad as the original's: bass 0 at 445 Hz, treble at 951 Hz. A boosted knob moves one corner
 * out, a cut knob the other. m: -1..1 */
typedef struct { float g, b, a; } sh1_t;          /* y = g (x - b x1) + a y1 */
static sh1_t shelf(float sr, float zero, float pole, int high)
{
    float z = expf(-TWO_PI * zero / sr), p = expf(-TWO_PI * pole / sr);
    sh1_t s; s.b = z; s.a = p;
    s.g = high ? (1.0f - p) / (1.0f - z) : (1.0f + p) / (1.0f + z);     /* (unity at the far end) */
    return s;
}
static void tone_run(jp_fx_t *f, const float *pv, float *l, float *r, int n)
{
    float b = jp_bip(pv[P_BASS]), t = jp_bip(pv[P_TREBLE]);
    float *x[2] = { l, r };
    for (int k = 0; k < 2; k++) {
        float m = k ? t : b;
        if (fabsf(m) < 0.004f) { memset(f->tz[k * 2], 0, sizeof f->tz[0] * 2); continue; }
        sh1_t s;
        if (!k) {
            /* bass: the DC gain is zero / pole */
            float g = m > 0 ? 1.0f / (1.0f - 0.95f * m) : 1.0f + 0.97f * m;
            s = m > 0 ? shelf(f->sr, 445.0f, 445.0f / g, 0) : shelf(f->sr, 445.0f * g, 445.0f, 0);
        } else {
            /* treble: the gain up there is pole / zero */
            float g = 1.0f + 4.5f * fabsf(m);
            s = m > 0 ? shelf(f->sr, 951.0f, 951.0f * g, 1) : shelf(f->sr, 951.0f * g, 951.0f, 1);
        }
        for (int c = 0; c < 2; c++) {
            float x1 = f->tz[k * 2][c], y1 = f->tz[k * 2 + 1][c], *q = x[c];
            for (int i = 0; i < n; i++) { float in = q[i]; y1 = s.g * (in - s.b * x1) + s.a * y1; x1 = in; q[i] = y1; }
            f->tz[k * 2][c] = x1; f->tz[k * 2 + 1][c] = fabsf(y1) < 1e-15f ? 0.0f : y1;
        }
    }
}

/* --------------------------------------------------------------------------------- multi-fx --- */
static inline float tap(const float *b, int n, int w, float d)
{
    /* d samples back from the newest, through four points (a moving tap keeps its top) */
    float rp = (float)w - d;
    if (rp < 0) rp += (float)n;
    int a = (int)rp; float t = rp - (float)a;
    float y0 = b[(a - 1) & (n - 1)], y1 = b[a & (n - 1)], y2 = b[(a + 1) & (n - 1)], y3 = b[(a + 2) & (n - 1)];
    float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}

/* All chorus, flanger and phase types are one structure: the mono sum goes into a line and is read at centre - d and
 * centre + d; the difference of the two, without its bass, is added on the left and taken away on the right - so the
 * width costs nothing in mono. The flangers and phasers also hear the line at twice the centre. d swings with a
 * triangle (or a sine): the pitch of the two moves apart in even steps, the shimmer of the JP's SUPER CHORUS. */
enum { SW_TRI, SW_SIN, SW_UP, SW_STAND };
typedef struct { float c, d; int swing; float rate, g, g3, fb, hp; int poles; } pair_t;
static const pair_t PAIR[] = {
    { 21.80f, 7.90f, SW_TRI, 0.07f, 0.790f, 0.0f, 0.0f, 70.0f, 2 },          /* super chorus slow */
    { 7.15f, 1.31f, SW_TRI, 0.42f, 0.793f, 0.0f, 0.0f, 70.0f, 2 },           /* mid */
    { 14.79f, 0.20f, SW_SIN, 4.04f, 0.745f, 0.0f, 0.0f, 400.0f, 1 },         /* fast */
    { 21.90f, 4.40f, SW_TRI, 0.14f, 0.872f, 0.0f, 0.0f, 1100.0f, 1 },        /* clear */
    { 2.03f, 0.58f, SW_TRI, 0.315f, 1.163f, 0.823f, 0.0f, 1100.0f, 1 },      /* flanger slow */
    { 2.01f, 1.28f, SW_TRI, 0.357f, 1.037f, 0.923f, 0.0f, 100.0f, 1 },       /* deep */
    { 1.80f, 0.25f, SW_SIN, 1.68f, 0.920f, 0.807f, 0.0f, 560.0f, 2 },        /* fast */
    { 0.30f, 0.105f, SW_UP, 0.18f, 1.144f, 0.0f, 0.35f, 1000.0f, 1 },        /* deep phasing */
    { 9.81f, 8.10f, SW_TRI, 0.08f, 0.897f, -0.801f, 0.0f, 400.0f, 1 },       /* jet phasing */
    { 17.66f, 0.24f, SW_TRI, 0.167f, 0.834f, -0.834f, 0.0f, 560.0f, 1 },     /* twisting */
    { 12.135f, 0.485f, SW_STAND, 0.0f, 0.755f, 0.0f, 0.0f, 1500.0f, 1 },     /* freeze phase 1 */
    { 35.34f, 0.49f, SW_STAND, 0.0f, 0.718f, 0.0f, 0.0f, 1500.0f, 1 },       /* freeze phase 2 */
};

static void mfx_run(jp_fx_t *f, const float *pv, float *l, float *r, int n)
{
    const int type = (int)lrintf(pv[P_MFX_TYPE]);
    const float level = pv[P_MFX_LEVEL];
    const float sr = f->sr;
    if (type != f->last_type) { f->mfb = f->mhp[0] = f->mhp[1] = 0; f->last_type = type; }   /* (another effect starts clean) */
    const float mix_to = level;
    if (mix_to <= 0.0001f && f->mix_s <= 0.0001f) {
        /* (silent: the line goes on, so an effect turned up starts with sound in it) */
        for (int i = 0; i < n; i++) { f->md[f->mdw] = 0.5f * (l[i] + r[i]); f->mdw = (f->mdw + 1) & (f->mdn - 1); }
        f->mix_s = 0;
        return;
    }
    const float sm = 1.0f - expf(-1.0f / (0.02f * sr));
    float *x[2] = { l, r };
    if (type <= MFX_FREEZE2) {
        const pair_t *p = &PAIR[type];
        const float inc = p->rate / sr, c = p->c * 0.001f * sr, dm = p->d * 0.001f * sr, hk = 1.0f - expf(-TWO_PI * p->hp / sr);
        for (int i = 0; i < n; i++) {
            f->mix_s += sm * (mix_to - f->mix_s);
            float ph = f->mph, d;
            switch (p->swing) {
            case SW_TRI: d = dm * (4.0f * fabsf(ph - 0.5f) - 1.0f); break;
            case SW_SIN: d = dm * sinf(TWO_PI * ph); break;
            case SW_UP: d = dm * (1.0f - 2.0f * fabsf(ph - 0.5f)); break;
            default: d = dm; break;
            }
            f->md[f->mdw] = 0.5f * (l[i] + r[i]) + p->fb * f->mfb;
            float w = p->g * (tap(f->md, f->mdn, f->mdw, fmaxf(c - d, 2.0f)) - tap(f->md, f->mdn, f->mdw, c + d));
            if (p->g3 != 0.0f) w += p->g3 * tap(f->md, f->mdn, f->mdw, 2.0f * c);
            f->mfb = tanh_s(w);
            for (int k = 0; k < p->poles; k++) { f->mhp[k] += hk * (w - f->mhp[k]); w -= f->mhp[k]; }
            f->mdw = (f->mdw + 1) & (f->mdn - 1);
            f->mph += inc; if (f->mph >= 1.0f) f->mph -= 1.0f;
            w *= f->mix_s * f->mix_s;
            l[i] += w;
            r[i] -= w;
        }
        return;
    }
    /* distortion: the level is its drive; a tone filter after it */
    const float lpc = 1.0f - expf(-TWO_PI * 5200.0f / sr);
    for (int i = 0; i < n; i++) {
        f->mix_s += sm * (mix_to - f->mix_s);
        float drive = 1.0f + 40.0f * f->mix_s * f->mix_s;
        float comp = 1.0f / (1.0f + 0.12f * (drive - 1.0f));
        for (int ch = 0; ch < 2; ch++) {
            float y = tanh_s(x[ch][i] * drive);
            y = y * 0.85f + 0.15f * y * y * y;
            f->dlp[ch] += lpc * (y - f->dlp[ch]);
            float wet = f->dlp[ch] * (0.5f + 0.5f * comp) * 0.9f;
            x[ch][i] = x[ch][i] * (1.0f - f->mix_s) + wet * f->mix_s * 0.55f;
        }
    }
}

/* ------------------------------------------------------------------------------------ delay --- */
static void delay_run(jp_fx_t *f, const float *pv, float bpm, float *l, float *r, int n)
{
    const float level = pv[P_DLY_LEVEL];
    const int type = (int)lrintf(pv[P_DLY_TYPE]);
    const int sy = (int)lrintf(pv[P_DLY_SYNC]);
    const float sr = f->sr;
    float secs;
    int longer = type == DT_PAN_LR || type == DT_PAN_RL || type == DT_PAN_LONG || type == DT_MONO_LONG;
    if (sy > 0 && bpm > 0) secs = JP_SYNC_BEATS[sy] * 60.0f / bpm;
    else if (longer) secs = 0.02f * powf(62.5f, pv[P_DLY_TIME]);      /* 20 ms .. 1.25 s */
    else secs = 0.001f * powf(400.0f, pv[P_DLY_TIME]);                 /* 1 ms .. 400 ms */
    float target = clampf(secs * sr, 4.0f, (float)(f->dln - 4));
    if (f->dtime < 0) f->dtime = target;
    if (level <= 0.0001f && f->dmix_s <= 0.0001f) {
        /* (silent: keep writing, so a delay turned up starts clean) */
        for (int i = 0; i < n; i++) { f->dl[0][f->dlw] = 0; f->dl[1][f->dlw] = 0; f->dlw = (f->dlw + 1) % f->dln; }
        f->dmix_s = 0; f->dtime = target;
        return;
    }
    const float fb = pv[P_DLY_FB] * 0.92f;
    const float dc = 1.0f - expf(-TWO_PI * 4800.0f / sr);
    const float sm = 1.0f - expf(-1.0f / (0.03f * sr)), ts = 1.0f - expf(-1.0f / (0.12f * sr));
    const int pan = type <= DT_PAN_LONG;
    for (int i = 0; i < n; i++) {
        f->dmix_s += sm * (level - f->dmix_s);
        const float dgain = swtd_dl_move(&f->dtime, &f->ddip, target, ts, 1.0f, sr);   /* (a jump dips and is there: no chirp, no bent echo) */
        float rp = (float)f->dlw - f->dtime;
        while (rp < 0) rp += (float)f->dln;
        int a = (int)rp; float fr = rp - (float)a;
        if (a >= f->dln) a = 0;            /* (just under 0 rounds up to the whole line) */
        int a1 = (a + 1) % f->dln;
        float yl = dgain * (f->dl[0][a] + (f->dl[0][a1] - f->dl[0][a]) * fr);
        float yr = dgain * (f->dl[1][a] + (f->dl[1][a1] - f->dl[1][a]) * fr);
        f->dlpf[0] += dc * (yl - f->dlpf[0]);
        f->dlpf[1] += dc * (yr - f->dlpf[1]);
        float in = (l[i] + r[i]) * 0.5f;
        float wl, wr;
        if (pan) {
            /* ping-pong: the first repeat on one side, then across */
            int rl = type == DT_PAN_RL;
            float inl = rl ? 0.0f : in, inr = rl ? in : 0.0f;
            wl = inl + tanh_s(f->dlpf[1] * fb);
            wr = inr + tanh_s(f->dlpf[0] * fb);
            if (type >= DT_PAN_SHORT) { wl = in * 0.7f + tanh_s(f->dlpf[1] * fb); wr = tanh_s(f->dlpf[0] * fb); }
        } else {
            wl = in + tanh_s(f->dlpf[0] * fb);
            wr = wl;
        }
        f->dl[0][f->dlw] = wl;
        f->dl[1][f->dlw] = wr;
        f->dlw = (f->dlw + 1) % f->dln;
        l[i] += f->dlpf[0] * f->dmix_s * 0.85f;
        r[i] += f->dlpf[1] * f->dmix_s * 0.85f;
    }
}

void jp_fx_run(jp_fx_t *f, const float *pv, float bpm, float *l, float *r, int n)
{
    tone_run(f, pv, l, r, n);
    mfx_run(f, pv, l, r, n);
    delay_run(f, pv, bpm, l, r, n);
}
