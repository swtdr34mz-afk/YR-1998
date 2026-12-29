/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The engine: voices (two oscillators, the filter, three envelopes), the two LFOs, the arpeggio, the effects. */
#include "jp.h"
#include "fx.h"
#include "swtd_vcm.h"
#include <math.h>
#include "swtd_out.h"
#include <stdlib.h>
#include <string.h>

#define TWO_PI 6.28318530718f
#define PI_F 3.14159265359f
#define CHUNK 16                         /* samples between the modulation's updates */
#define FBN 8192                         /* the feedback oscillator's delay line */

#include "jp_law.h"
/* The voices run at twice the plug-in's rate (88.2 / 96 kHz: the original's DSPs run at 88.2) and come down through a
 * half-band low-pass. JP_OS 1 leaves that out (slow processors); a host already at 88.2 kHz or more needs none. */
#ifndef JP_OS
#if defined(__arm__) && !defined(__aarch64__)
#define JP_OS 1                          /* (the 32-bit MPCs) */
#else
#define JP_OS 2
#endif
#endif
#define JP_VOICE_GAIN 0.50f              /* a voice in the mix */
#define HB_N 24                          /* the half-band: taps to each side of its middle that are not 0 */

static void half_band_make(struct jp *s);
float jp_tempo_of(float v);

typedef struct { int stage; float lvl; } env_t;      /* 0 idle, 1 attack, 2 decay, 3 sustain, 4 release */

typedef struct {
    int on, gate, note, held_by_pedal;
    unsigned age;
    float vel, pan, uni;                 /* uni: its unison offset (semitones) */
    float pitch, target;                 /* semitones (glide) */
    float ph[7], ph2, phm;               /* phm: OSC 1's cycle as SYNC takes it */
    float hp_x, hp_y;                    /* the super saw's high-pass at its own pitch */
    float fb[FBN]; int fbw; float fb_dc;
    float n1a, n1b, n2a, n2b;            /* the noise waves' own resonant low-pass (osc 1, osc 2) */
    float s1a, s1b, s2a, s2b;            /* the filter's two stages */
    env_t pe, fe, ae;
    float fade;                          /* LFO 1's fade in (0..1) */
    float sh_held;
    float gain, gain_to;                 /* the amp (smoothed across a chunk) */
    float last1;
    uint32_t rnd;
    int ch;                              /* MPE: its channel; its own bend, pressure, slide (around 0) */
    float mbend, mpress, mslide;
} voice_t;

typedef struct { float step, swing; int adv; float gate[16], vel[16]; } beat_t;

struct jp {
    float sr, v[JP_NPARAM];
    int os;                              /* the voices' oversampling (1 or 2), its half-band and its memory */
    float hb[HB_N], hbm[2][4 * HB_N];    /* (4 HB_N - 1 inputs back) */
    float tg[JP_NPARAM], s1[JP_NPARAM];   /* the knobs' targets and the first of two smoothing stages (v: the second) */
    int sm_live;                         /* (rendering: knobs glide from now on) */
    voice_t vo[JP_MAXVOICE];
    swtd_vcm_card_t vcm[JP_MAXVOICE * 2];   /* VCM: a card per voice and oscillator */
    float vcm_at;
    int nvoice;
    unsigned clock;
    /* playing */
    float bend, wheel, press, bright;
    int mpe, note_ch;                    /* MPE on; the channel of the note being started */
    float ch_bend[17], ch_press[17], ch_slide[17];   /* MPE: each channel's last (slide: around 0) */
    int sustain;
    int stack[128], nstack;              /* the keys held (in order) for mono and the arpeggio */
    float stack_vel[128];
    float last_pitch;
    /* LFOs */
    float l1ph, l1, l1_sh, l2ph, l2;
    uint32_t rnd;
    /* tempo */
    double bpm, ppq; int playing;
    /* arpeggio */
    int arp_notes[128]; float arp_vel[128]; int arp_n;
    int arp_latched;                     /* (hold: the chord stays until the next one) */
    int arp_keys_down;
    double arp_t;                        /* in beats */
    int arp_step, arp_pos, arp_dir, arp_cur, arp_shown;
    double arp_off_at; int arp_sounding;
    double last_ppq; int was_playing;
    /* effects */
    jp_fx_t fx;
    float out_level, overload_t;
    swtd_out_t ostage; float ostage_sr;  /* the output stage (swtd_out.h, as OBERBUERGERMEISTER's) */
    unsigned char kcount[128];   /* how often a key is down: a DAW may start a note again before ending it */
    unsigned kagain[128];   /* when it came again (the old note-off follows at once, in a DAW) */
    unsigned keyclock;
};

/* ----------------------------------------------------------------------------------- helpers --- */
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float u(const jp_t *s, int p) { return s->v[p]; }
static inline float bp(const jp_t *s, int p) { return jp_bip(s->v[p]); }
static inline int ch(const jp_t *s, int p) { return (int)lrintf(s->v[p]); }
static inline float frand(uint32_t *r) { *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5; return (float)(*r >> 8) / 16777216.0f; }
static inline float sgnsq(float x) { return x * fabsf(x); }
static inline float fast_tanh(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
static inline float n2f(float n) { return 440.0f * exp2f((n - 69.0f) / 12.0f); }

static inline float blep(float t, float dt)
{
    if (t < dt) { float x = t / dt; return x + x - x * x - 1.0f; }
    if (t > 1.0f - dt) { float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
    return 0.0f;
}
static inline float saw_bl(float t, float dt) { return 2.0f * t - 1.0f - blep(t, dt); }
static inline float sqr_bl(float t, float dt, float pw)
{
    float y = t < pw ? 1.0f : -1.0f;
    y += blep(t, dt);
    float t2 = t - pw; if (t2 < 0) t2 += 1.0f;
    y -= blep(t2, dt);
    return y;
}
static inline float tri(float t) { return 4.0f * fabsf(t - 0.5f) - 1.0f; }
static inline float fold(float x)
{
    for (int k = 0; k < 6 && (x > 1.0f || x < -1.0f); k++) x = x > 1.0f ? 2.0f - x : -2.0f - x;
    return x;
}
static inline float wrap1(float t) { return t - floorf(t); }

/* the super saw: the seven saws' offsets, its detune and mix curves (after the JP-8000's as measured) */
static const float SS_OFF[7] = { -0.11002313f, -0.06288439f, -0.01952356f, 0.0f, 0.01991221f, 0.06216538f, 0.10745242f };
static float ss_detune(float x)
{
    return ((((((((((10028.7312891634f * x - 50818.8652045924f) * x + 111363.4808729368f) * x - 138150.6761080548f) * x
             + 106649.6679158292f) * x - 53046.9642751875f) * x + 17019.9518580080f) * x - 3425.0836591318f) * x
             + 404.2703938388f) * x - 24.1878824391f) * x + 0.6717417634f) * x + 0.0030115596f;
}

/* ------------------------------------------------------------------------------- the patterns --- */
static const beat_t BEATS[JP_NBEAT] = {
#define ALL(g) { g, g, g, g, g, g, g, g, g, g, g, g, g, g, g, g }
#define ONE { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }
    { 1.0f, 0, 1, ALL(0.5f), ONE },
    { 2.0f / 3, 0, 1, ALL(0.5f), ONE },
    { 0.5f, 0, 1, ALL(0.5f), ONE },
    { 1.0f / 3, 0, 1, ALL(0.5f), ONE },
    { 0.25f, 0, 1, ALL(0.5f), ONE },
    { 0.125f, 0, 1, ALL(0.5f), ONE },
    { 0.25f, 0.33f, 1, ALL(0.45f), { 1, .7f, 1, .7f, 1, .7f, 1, .7f, 1, .7f, 1, .7f, 1, .7f, 1, .7f } },
    { 0.75f, 0, 1, ALL(0.5f), ONE },
    { 0.5f, 0, 1, { 0, .5f, 0, .5f, 0, .5f, 0, .5f, 0, .5f, 0, .5f, 0, .5f, 0, .5f }, ONE },
    { 0.25f, 0, 1, { .5f, .5f, 0, .5f, .5f, .5f, 0, .5f, .5f, .5f, 0, .5f, .5f, .5f, 0, .5f }, { 1, .6f, 0, .8f, 1, .6f, 0, .8f, 1, .6f, 0, .8f, 1, .6f, 0, .8f } },
    { 0.25f, 0, 1, { .9f, .3f, .9f, 0, .9f, .3f, 0, .9f, .9f, .3f, .9f, 0, .9f, 0, .9f, .3f }, ONE },
    { 0.25f, 0, 1, { .5f, 0, .5f, .5f, 0, .5f, .5f, 0, .5f, 0, .5f, .5f, .5f, 0, .5f, 0 }, { 1, 0, .6f, .7f, 0, 1, .6f, 0, 1, 0, .6f, .8f, .7f, 0, 1, 0 } },
    { 0.25f, 0, 1, { 1, 0, 0, .5f, 0, 0, .5f, 0, 1, 0, .5f, 0, 0, .5f, 0, .5f }, { 1, 0, 0, .7f, 0, 0, .8f, 0, 1, 0, .7f, 0, 0, .8f, 0, .6f } },
    { 0.25f, 0, 4, ALL(0.4f), { 1, .6f, .36f, .2f, 1, .6f, .36f, .2f, 1, .6f, .36f, .2f, 1, .6f, .36f, .2f } },
    { 0.25f, 0, 1, ALL(0.5f), { 1, .55f, .55f, 1, .55f, .55f, 1, .55f, 1, .55f, .55f, 1, .55f, .55f, 1, .55f } },
    { 0.125f, 0, 1, { .4f, .4f, .4f, .4f, 0, 0, .4f, 0, .4f, .4f, 0, .4f, 0, .4f, .4f, 0 }, ONE },
#undef ALL
#undef ONE
};

/* ------------------------------------------------------------------------------------- setup --- */
static const int VOICES[] = { 4, 6, 8, 10, 12, 16 };

jp_t *jp_new(float sr)
{
    jp_t *s = (jp_t *)calloc(1, sizeof(jp_t));
    if (!s) return 0;
    for (int p = 0; p < JP_NPARAM; p++) s->v[p] = jp_param_info(p)->def;
    for (int i_ = 0; i_ < JP_NPARAM; i_++) s->tg[i_] = s->s1[i_] = s->v[i_];
    swtd_vcm_make(s->vcm, JP_MAXVOICE, 2, swtd_vcm_seed("yr-1998"), 0.0f);   /* (VCM off: neutral cards) */
    s->rnd = 0x9E3779B9u;
    s->bright = 0.5f;
    s->nvoice = 10;
    s->last_pitch = 60;
    for (int i = 0; i < JP_MAXVOICE; i++) s->vo[i].rnd = 0x1234567u * (uint32_t)(i + 1);
    if (!jp_fx_init(&s->fx, sr)) { free(s); return 0; }
    jp_set_rate(s, sr);
    return s;
}

void jp_free(jp_t *s)
{
    if (!s) return;
    jp_fx_free(&s->fx);
    free(s);
}

void jp_set_rate(jp_t *s, float sr)
{
    if (sr < 8000.0f) sr = 44100.0f;
    if (sr != s->sr) { jp_fx_free(&s->fx); jp_fx_init(&s->fx, sr); }
    s->sr = sr;
    half_band_make(s);
    for (int i = 0; i < JP_MAXVOICE; i++) { uint32_t r = s->vo[i].rnd; memset(&s->vo[i], 0, sizeof(voice_t)); s->vo[i].rnd = r; }
    s->arp_n = 0; s->arp_sounding = 0; s->nstack = 0;
    jp_fx_clear(&s->fx);
}

/* knobs glide (two stages of 12 ms): a host's automation in big blocks and a knob's steps make no stairs, no zipper;
   choices and switches jump */
static int sm_ok(int p)
{
    /* (the envelopes' times and levels are read once per stage, not heard as a sweep: smoothed they would still be
       on their way when a note follows a patch change or an automation jump - an attack of 9 s heard as 0) */
    switch (p) {
    case P_P_A: case P_P_D:
    case P_F_A: case P_F_D: case P_F_S: case P_F_R:
    case P_A_A: case P_A_D: case P_A_S: case P_A_R:
    case P_L1_FADE: case P_PORTA_TIME:
        return 0;
    }
    int k = jp_param_info(p)->kind;
    return (k == PK_UNI || k == PK_BI);
}
static void sm_set(jp_t *s, int p, float x)
{
    s->tg[p] = x;
    if (!s->sm_live || !sm_ok(p)) s->v[p] = s->s1[p] = x;
}
static void sm_run(jp_t *s, int m)
{
    s->sm_live = 1;
    const float k = 1.0f - expf(-(float)m / (0.012f * s->sr));
    for (int p = 0; p < JP_NPARAM; p++) {
        float t = s->tg[p];
        if (s->v[p] == t && s->s1[p] == t) continue;
        s->s1[p] += (t - s->s1[p]) * k;
        s->v[p] += (s->s1[p] - s->v[p]) * k;
        if (fabsf(s->v[p] - t) < 1e-6f && fabsf(s->s1[p] - t) < 1e-6f) s->v[p] = s->s1[p] = t;
    }
}

void jp_param(jp_t *s, int p, float v)
{
    if (p < 0 || p >= JP_NPARAM) return;
    float m = jp_param_max(p);
    sm_set(s, p, clampf(v, 0.0f, m));
    if (p == P_VOICES) {
        int n = VOICES[ch(s, P_VOICES)];
        for (int i = n; i < JP_MAXVOICE; i++) s->vo[i].on = 0;
        s->nvoice = n;
    }
    if (p == P_ARP_ON && s->v[p] < 0.5f) {
        /* (the arpeggio off: its note stops, the keys held play as they are) */
        for (int i = 0; i < s->nvoice; i++) if (s->vo[i].gate) { s->vo[i].gate = 0; if (s->vo[i].ae.stage) s->vo[i].ae.stage = 4, s->vo[i].fe.stage = 4; }
        s->arp_sounding = 0; s->arp_latched = 0;
    }
}
float jp_get(const jp_t *s, int p) { return p >= 0 && p < JP_NPARAM ? s->tg[p] : 0.0f; }

void jp_transport(jp_t *s, double bpm, double ppq, int playing) { s->bpm = bpm; s->ppq = ppq; s->playing = playing; }

float jp_tempo(const jp_t *s)
{
    if (ch(s, P_ARP_SYNC) && s->bpm > 0) return (float)s->bpm;
    return jp_tempo_of(u(s, P_ARP_TEMPO));
}

/* -------------------------------------------------------------------------------- envelopes --- */
static void env_gate(env_t *e, int retrig)
{
    if (retrig || e->stage == 0) e->stage = 1;
    else if (e->stage == 4) e->stage = 1;
}
/* one step of an envelope; ka, kd, kr: exp(-dt / tau) of its stages (jp_tau) */
static inline float env_tick(env_t *e, float ka, float kd, float sus, float kr)
{
    switch (e->stage) {
    case 1:
        e->lvl = JP_ENV_TARGET - (JP_ENV_TARGET - e->lvl) * ka;
        if (e->lvl >= 1.0f) { e->lvl = 1.0f; e->stage = 2; }
        break;
    case 2:
        e->lvl = sus + (e->lvl - sus) * kd;
        if (fabsf(e->lvl - sus) < 1e-4f) { e->lvl = sus; e->stage = 3; }
        break;
    case 3: e->lvl += (sus - e->lvl) * (1.0f - kd); break;     /* (the sustain knob moved: there at the decay's pace) */
    case 4:
        e->lvl *= kr;
        if (e->lvl < 1e-3f) { e->lvl = 0; e->stage = 0; }      /* (-60 dB: over) */
        break;
    default: e->lvl = 0;
    }
    return e->lvl;
}
/* the pitch envelope: attack up, decay down to nothing */
static inline float penv_tick(env_t *e, float ka, float kd)
{
    if (e->stage == 1) {
        e->lvl = JP_ENV_TARGET - (JP_ENV_TARGET - e->lvl) * ka;
        if (e->lvl >= 1.0f) { e->lvl = 1.0f; e->stage = 2; }
    } else if (e->stage >= 2) {
        e->lvl *= kd;
        if (e->lvl < 1e-5f) { e->lvl = 0; e->stage = 0; }
    }
    return e->lvl;
}
static inline float env_k(float u_, float dt) { return expf(-dt / jp_tau(u_)); }

/* -------------------------------------------------------------------------------------- LFOs --- */
static void lfo_run(jp_t *s, int n)
{
    float dt = (float)n / s->sr;
    int sy = ch(s, P_L1_SYNC);
    float r1;
    if (sy > 0) r1 = jp_tempo(s) / 60.0f / JP_SYNC_BEATS[sy];
    else r1 = jp_lfo1_hz(u(s, P_L1_RATE));
    float prev = s->l1ph;
    if (sy > 0 && s->playing && s->bpm > 0) s->l1ph = (float)fmod(s->ppq / JP_SYNC_BEATS[sy], 1.0);
    else s->l1ph = wrap1(s->l1ph + r1 * dt);
    if (s->l1ph < prev) s->l1_sh = frand(&s->rnd) * 2.0f - 1.0f;
    float t = s->l1ph;
    switch (ch(s, P_L1_WAVE)) {
    case LW_TRI: s->l1 = -tri(t); break;
    case LW_SAW: s->l1 = 1.0f - 2.0f * t; break;
    case LW_SQR: s->l1 = t < 0.5f ? 1.0f : -1.0f; break;
    default: s->l1 = s->l1_sh; break;
    }
    float r2 = jp_lfo2_hz(u(s, P_L2_RATE));
    s->l2ph = wrap1(s->l2ph + r2 * dt);
    s->l2 = tri(wrap1(s->l2ph + 0.25f)) * (tri(0.25f) < 0 ? -1.0f : 1.0f);
}

/* -------------------------------------------------------------------------------- the voice --- */
/* the plain waves OSC 1 and OSC 2 share. dt: the step (its size, for the corners) */
static inline float osc_square(float t, float dt, float shape)
{
    /* its width 50 .. 97 %, without the DC that brings */
    float pw = fminf(0.5f + 0.472f * shape, 0.95f);
    return sqr_bl(t, dt, pw) - (2.0f * pw - 1.0f);
}
static inline float osc_saw(float t, float dt, float shape)
{
    /* the original's saw is a saw plus a cubic: harmonic n at 1/n + b/n^3 - at SHAPE 0 the fundamental is twice a plain
       saw's (its weight), turning SHAPE up takes it away and then brings it back upside down (b: 1.06 .. -3.5) */
    float b = 1.2118f - 4.70f * fmaxf(shape, 0.0334f);
    return 0.6035f * (saw_bl(t, dt) - 13.1595f * b * t * (t - 0.5f) * (t - 1.0f));
}
static inline float osc_tri(float t, float shape)
{
    float x = tri(t);
    return shape < 0.002f ? -x : fold(-x * (1.0f + 4.0f * shape));
}
static inline float osc_trimod(float t, float dt, float off)
{
    /* TRIANGLE MOD: one triangle, louder than the range holds, wrapped round at its edges; OFFSET moves how much (four
       jumps a cycle, their corners taken off) */
    float g = clampf(1.635f - 0.967f * (off - 0.5f), 1.375f, 2.02f), q = 0.25f / g, y = g * tri(t);
    if (y > 1.0f) y -= 2.0f; else if (y < -1.0f) y += 2.0f;
    y += blep(wrap1(t - 0.25f + q), dt) + blep(wrap1(t - 0.25f - q), dt);
    y -= blep(wrap1(t - 0.75f + q), dt) + blep(wrap1(t - 0.75f - q), dt);
    return y;
}
typedef struct { float a1, a2, a3; } lpk_t;       /* a low-pass section's numbers for a chunk */
static inline lpk_t lp_k(float hz, float k, float sr)
{
    float g = tanf(PI_F * clampf(hz, 5.0f, sr * 0.45f) / sr);
    lpk_t c; c.a1 = 1.0f / (1.0f + g * (g + k)); c.a2 = g * c.a1; c.a3 = g * c.a2;
    return c;
}
static inline float osc_noise(voice_t *v, const lpk_t *c, float *s1, float *s2)
{
    float x = frand(&v->rnd) * 2.0f - 1.0f;
    float v3 = x - *s2, v1 = c->a1 * *s1 + c->a2 * v3, v2 = *s2 + c->a2 * *s1 + c->a3 * v3;
    *s1 = 2.0f * v1 - *s1; *s2 = 2.0f * v2 - *s2;
    return fabsf(v2) < 2.0f ? v2 : (v2 < 0 ? -2.0f : 2.0f) + 2.0f * fast_tanh((v2 - (v2 < 0 ? -2.0f : 2.0f)) * 0.5f);
}
/* straight up to 3 x full scale, then round, never past 5 x: only a screaming resonance gets there */
static inline float shoulder(float x)
{
    float a = fabsf(x);
    if (a <= 3.0f) return x;
    a = 3.0f + 2.0f * fast_tanh((a - 3.0f) * 0.5f);
    return x < 0 ? -a : a;
}
/* the feedback oscillator's line, d samples back; doubled and held to the range, as in the original */
static inline float fb_tap(const voice_t *v, float d)
{
    float rp = (float)v->fbw - d;
    if (rp < 0) rp += (float)FBN;
    int a = (int)rp; float fr = rp - (float)a;
    a &= FBN - 1;
    return clampf(2.0f * (v->fb[a] + (v->fb[(a + 1) & (FBN - 1)] - v->fb[a]) * fr), -1.0f, 1.0f);
}

/* a voice's chunk, n samples at the plug-in's rate: added to l, r at s->os times that rate */
static void voice_render(jp_t *s, voice_t *v, float *l, float *r, int n)
{
    const float cdt = (float)n / s->sr;
    n *= s->os;
    const float sr = s->sr * (float)s->os;
    /* VCM: this voice's card (made again only when the amount changes) */
    if (u(s, P_VCM) != s->vcm_at) { s->vcm_at = u(s, P_VCM); swtd_vcm_make(s->vcm, JP_MAXVOICE, 2, swtd_vcm_seed("yr-1998"), s->vcm_at); }
    const swtd_vcm_card_t *vc = &s->vcm[(v - s->vo) * 2];
    /* ------------------------------------------------ the chunk's modulation */
    float vel = v->vel;
    /* glide */
    if (v->pitch != v->target) {
        float tau = ch(s, P_PORTA) ? 0.002f + 2.5f * u(s, P_PORTA_TIME) * u(s, P_PORTA_TIME) : 0.0f;
        if (tau <= 0.0f) v->pitch = v->target;
        else {
            v->pitch = v->target + (v->pitch - v->target) * expf(-cdt / tau);
            if (fabsf(v->pitch - v->target) < 0.002f) v->pitch = v->target;
        }
    }
    if (v->fade < 1.0f) {
        if (u(s, P_L1_FADE) <= 0.0f) v->fade = 1.0f;
        else v->fade = fminf(1.0f, JP_ENV_TARGET - (JP_ENV_TARGET - v->fade) * env_k(u(s, P_L1_FADE), cdt));
    }
    const float l1 = s->l1 * v->fade, l2 = s->l2, edt = cdt / vc[0].env;   /* (the card: its envelopes a shade quicker or slower) */
    float pe = penv_tick(&v->pe, env_k(u(s, P_P_A), cdt), env_k(u(s, P_P_D), cdt));
    float fe = env_tick(&v->fe, env_k(u(s, P_F_A), edt), env_k(u(s, P_F_D), edt), u(s, P_F_S), env_k(u(s, P_F_R), edt));

    float pitch = v->pitch + v->uni + (float)(ch(s, P_SHIFT) - 2) * 12.0f + bp(s, P_TUNE) * 0.5f
                + s->bend * (float)ch(s, P_BEND) + (s->mpe && v->ch >= 2 ? v->mbend * 48.0f : 0.0f)
                + jp_depth(bp(s, P_P_ENV)) * JP_PENV_ST * pe
                + jp_depth(bp(s, P_P_LFO1)) * JP_LFO_ST * l1 + s->wheel * u(s, P_WHEEL_LFO) * 1.2f * l1
                + jp_depth(bp(s, P_L2_PITCH)) * JP_LFO_ST * l2;
    float f1 = clampf(n2f(pitch + vc[0].cents * 0.01f), 1.0f, sr * 0.45f);
    float f2 = clampf(n2f(pitch + vc[1].cents * 0.01f + (float)(ch(s, P_O2_RANGE) - 24) + bp(s, P_O2_FINE) * 0.5f), 1.0f, sr * 0.45f);
    const float inc1 = f1 / sr, inc2 = f2 / sr;

    /* the filter: one or two equal resonant sections; a loud resonance is turned down (24 dB: between the sections) */
    const int ftype = ch(s, P_F_TYPE), slope = ch(s, P_F_SLOPE);
    float fdepth = bp(s, P_F_ENV) * (1.0f - u(s, P_F_VEL) + u(s, P_F_VEL) * vel);
    float oct = jp_cut_oct(u(s, P_F_CUT)) + jp_depth(fdepth) * JP_FENV_OCT * fe
              + (jp_depth(bp(s, P_F_LFO1)) * l1 + jp_depth(bp(s, P_L2_FILTER)) * l2) * 2.0f
              + (bp(s, P_F_KEY) * (bp(s, P_F_KEY) > 0 ? 2.0f : 1.0f) * (v->pitch - 60.0f)   /* (up: full is two octaves an octave) */
                
                 + (s->mpe && v->ch >= 2 ? v->mslide : s->bright - 0.5f) * 72.0f                     /* (MPE: the note's own) */
                 + bp(s, P_AT_CUT) * 36.0f * (s->mpe && v->ch >= 2 ? v->mpress : s->press) + vc[0].cutoff * 12.0f) / 12.0f;
    const float fc = clampf(JP_CUT_MID * exp2f(clampf(oct, -12.0f, 12.0f)), 5.0f, ftype == FT_LPF ? fminf(22000.0f, sr * 0.45f) : JP_CUT_HB_MAX);
    const float res = clampf(u(s, P_F_RES) + vc[0].reso, 0.0f, 1.0f), Q = jp_q(res), k = 1.0f / Q;
    const lpk_t fl = lp_k(fc, k, sr);
    const float ftrim = slope == FS_24 ? JP_Q0 / Q : powf(JP_Q0 / Q, 0.1f);
    /* (and at the very top, high cutoffs come down with it: no whistle louder than the note) */
    const float fout = slope == FS_24 && res > 0.913f ? exp2f(-0.0344f * clampf((res - 0.913f) / 0.04f, 0.0f, 1.0f) * fmaxf(0.0f, u(s, P_F_CUT) * 127.0f - 64.0f)) : 1.0f;

    /* the amp */
    const float adt = 1.0f / sr / vc[0].env;
    const float aa = env_k(u(s, P_A_A), adt), ad = env_k(u(s, P_A_D), adt), as = u(s, P_A_S), ar = env_k(u(s, P_A_R), adt);
    float gain = u(s, P_A_LEVEL) * (1.0f - u(s, P_A_VEL) + u(s, P_A_VEL) * vel) * vc[0].level * JP_VOICE_GAIN;
    gain *= clampf(1.0f + jp_depth(bp(s, P_A_LFO1)) * l1, 0.0f, 2.0f);
    gain *= clampf(1.0f + jp_depth(bp(s, P_L2_AMP)) * l2, 0.0f, 2.0f);

    /* the oscillators' settings */
    const int w1 = ch(s, P_O1_WAVE), w2 = ch(s, P_O2_WAVE);
    const float c1 = u(s, P_O1_C1), c2 = u(s, P_O1_C2), d1 = u(s, P_O2_C1), d2 = u(s, P_O2_C2);
    /* SUPER SAW and FEEDBACK take neither X-MOD nor give a SYNC (they have no one cycle), as in the original */
    const int own = w1 == W1_SUPERSAW || w1 == W1_FEEDBACK;
    const int sync = ch(s, P_O2_SYNC) && !own, ring = ch(s, P_RING);
    /* balance: both full in the middle, one going down to each side */
    const float bal = (float)(jp_u127(u(s, P_BALANCE)) - 64);
    const float g1 = bal > 0 ? (63.0f - bal) / 63.0f : 1.0f, g2 = bal < 0 ? (64.0f + bal) / 64.0f : 1.0f;
    /* ctrl 2 of the plain waves: LFO 1 on ctrl 1 */
    const float sh1 = clampf(c1 + c2 * l1 * 0.5f, 0.0f, 1.0f);
    const float sh2 = clampf(d1 + d2 * l1 * 0.5f, 0.0f, 1.0f);
    /* x-mod: OSC 2 moves OSC 1's frequency by so many hertz, through zero (a square and a saw less than a triangle) */
    const float xm = own ? 0.0f : 69.0f * 127.0f * u(s, P_XMOD) / sr * (w2 == W2_SQUARE ? 0.296f - 0.019f * sh2 : w2 == W2_SAW ? 0.5f : 1.0f)
                                  * (sync && w2 != W2_SQUARE ? 0.623f : 1.0f);
    /* super saw */
    float ssd = c1 > 0.0f ? ss_detune(c1) : 0.0f, ssinc[7];
    for (int i = 0; i < 7; i++) ssinc[i] = inc1 * (1.0f + SS_OFF[i] * ssd);
    const float ss_c = -0.55366f * c2 + 0.99785f, ss_s = -0.73764f * c2 * c2 + 1.2841f * c2 + 0.044372f;
    const float hp_a = 1.0f / (1.0f + TWO_PI * f1 / sr);
    /* noise: its colour and resonance */
    const lpk_t nk1 = lp_k(jp_noise_hz(c1), 1.0f / jp_noise_q(c2), sr), nk2 = lp_k(jp_noise_hz(d1), 1.0f / jp_noise_q(d2), sr);
    /* feedback: a saw into a loop with two taps, one period back and HARMONICS of one (1/2 .. 1) */
    const float fb_p = clampf(1.0f / inc1, 4.0f, (float)(FBN - 4)), fb_h = fmaxf(2.0f, fb_p * (0.5f + 0.5f * c1));
    const float fb_g = 0.797f * (1.0f - (1.0f - c2) * (1.0f - c2)), fb_srv = 1.0f / 256.0f * 88200.0f / sr;

    float g0 = v->gain;
    v->gain_to = gain;
    const float dg = (gain - g0) / (float)n;
    const float pl = cosf((v->pan + 1.0f) * PI_F * 0.25f), pr = sinf((v->pan + 1.0f) * PI_F * 0.25f);
    const int bl_saws = sr < 64000.0f;         /* (JP_OS 1: rounded corners instead of the higher rate) */
    const int need2 = g2 > 0.0f || ring || xm != 0.0f, s24 = slope == FS_24;

    for (int i = 0; i < n; i++) {
        /* OSC 2 first (OSC 1 hears it through X-MOD) */
        float o2 = 0.0f;
        if (need2) switch (w2) {
        case W2_SQUARE: o2 = osc_square(v->ph2, inc2, sh2); break;
        case W2_SAW: o2 = osc_saw(v->ph2, inc2, sh2); break;
        case W2_TRI: o2 = osc_tri(v->ph2, sh2); break;
        default: o2 = osc_noise(v, &nk2, &v->n2a, &v->n2b); break;
        }
        const float i1 = inc1 + xm * o2;
        /* OSC 1 */
        float o1;
        switch (w1) {
        case W1_SUPERSAW: {
            /* seven bare saws: what folds back at this rate is the air of it; the high-pass at the note takes the mud */
            float sd = 0.0f;
            for (int j = 0; j < 7; j++) {
                if (j != 3) sd += bl_saws ? 0.5f * (saw_bl(v->ph[j], ssinc[j]) + 1.0f) : v->ph[j];
                v->ph[j] += ssinc[j];
                if (v->ph[j] >= 1.0f) v->ph[j] -= 1.0f;
            }
            float c = v->ph[3] - ssinc[3]; if (c < 0.0f) c += 1.0f;
            float acc = (bl_saws ? saw_bl(c, ssinc[3]) : 2.0f * c - 1.0f) * ss_c + (2.0f * sd - 6.0f) * ss_s;
            o1 = hp_a * (v->hp_y + acc - v->hp_x);
            v->hp_x = acc; v->hp_y = o1;
            o1 *= 0.71f;
            break;
        }
        case W1_TRIMOD: o1 = osc_trimod(v->ph[0], inc1, sh1); break;
        case W1_NOISE: o1 = osc_noise(v, &nk1, &v->n1a, &v->n1b); break;
        case W1_FEEDBACK: {
            float x = clampf((2.0f * v->ph[0] - 1.0f) * (70.0f / 128.0f) + fb_tap(v, fb_p) * (40.0f / 128.0f) + fb_tap(v, fb_h) * fb_g, -1.0f, 1.0f);
            x = clampf(0.998f * x + v->fb_dc, -1.0f, 1.0f);
            v->fb_dc -= x * fb_srv;                /* (takes the DC out of the loop) */
            x *= 42.0f / 64.0f;
            v->fb[v->fbw] = x; v->fbw = (v->fbw + 1) & (FBN - 1);
            o1 = x * 1.31f;
            break;
        }
        case W1_SQUARE: o1 = osc_square(v->ph[0], inc1, sh1); break;
        case W1_SAW: o1 = osc_saw(v->ph[0], inc1, sh1); break;
        default: o1 = osc_tri(v->ph[0], sh1); break;
        }
        if (w1 != W1_SUPERSAW) v->ph[0] = wrap1(v->ph[0] + i1);
        /* OSC 2 on; SYNC: it starts again with OSC 1's cycle (its own pitch, X-MOD left out), where in the sample that was */
        v->ph2 += inc2;
        if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
        v->phm += inc1;
        if (v->phm >= 1.0f) { v->phm -= 1.0f; if (sync) v->ph2 = wrap1(v->phm * (inc2 / inc1)); }
        float x = o1 * g1 + (ring ? o1 * o2 : o2) * g2, y;
        /* the filter */
        {
            float v3 = x - v->s1b, v1 = fl.a1 * v->s1a + fl.a2 * v3, v2 = v->s1b + fl.a2 * v->s1a + fl.a3 * v3;
            v->s1a = 2.0f * v1 - v->s1a; v->s1b = 2.0f * v2 - v->s1b;
            y = (ftype == FT_LPF ? v2 : ftype == FT_BPF ? v1 : x - k * v1 - v2) * ftrim;
            if (s24) {
                x = y;
                v3 = x - v->s2b; v1 = fl.a1 * v->s2a + fl.a2 * v3; v2 = v->s2b + fl.a2 * v->s2a + fl.a3 * v3;
                v->s2a = 2.0f * v1 - v->s2a; v->s2b = 2.0f * v2 - v->s2b;
                y = (ftype == FT_LPF ? v2 : ftype == FT_BPF ? v1 : x - k * v1 - v2) * fout;
            }
        }
        g0 += dg;
        y = shoulder(y) * env_tick(&v->ae, aa, ad, as, ar) * g0;
        l[i] += y * pl;
        r[i] += y * pr;
    }
    v->gain = gain;
    if (v->ae.stage == 0) v->on = 0;
}

/* ---------------------------------------------------------------------------------- voices --- */
static int find_voice(jp_t *s)
{
    int best = -1; unsigned oldest = 0xffffffffu;
    for (int i = 0; i < s->nvoice; i++) if (!s->vo[i].on) return i;
    /* steal: a released voice first (the quietest), then the oldest */
    float q = 2.0f;
    for (int i = 0; i < s->nvoice; i++)
        if (!s->vo[i].gate && s->vo[i].ae.lvl < q) { q = s->vo[i].ae.lvl; best = i; }
    if (best >= 0) return best;
    for (int i = 0; i < s->nvoice; i++) if (s->vo[i].age < oldest) { oldest = s->vo[i].age; best = i; }
    return best < 0 ? 0 : best;
}

static void voice_start(jp_t *s, voice_t *v, int note, float vel, float uni, float pan, float from, int retrig)
{
    int was = v->on;
    v->on = 1; v->gate = 1; v->note = note; v->vel = vel; v->uni = uni; v->pan = pan; v->held_by_pedal = 0;
    {   /* MPE: a note on its own channel starts with that channel's bend, pressure and slide */
        const int c_ = s->note_ch, own_ = s->mpe && c_ >= 2 && c_ <= 16;
        v->ch = c_;
        v->mbend = own_ ? s->ch_bend[c_] : 0.0f;
        v->mpress = own_ ? s->ch_press[c_] : 0.0f;
        v->mslide = own_ ? s->ch_slide[c_] : 0.0f;
    }
    v->age = ++s->clock;
    v->target = (float)note;
    v->pitch = ch(s, P_PORTA) ? from : (float)note;
    if (retrig || !was) {
        env_gate(&v->ae, 0); env_gate(&v->fe, 0);
        v->pe.stage = 1; v->pe.lvl = 0;
        if (!was) {
            v->gain = 0; v->s1a = v->s1b = v->s2a = v->s2b = 0;
            v->ae.lvl = 0; v->fe.lvl = 0;
            /* (free-running: every voice its own phases, as on the JP) */
            for (int j = 0; j < 7; j++) v->ph[j] = frand(&v->rnd);
            v->ph2 = frand(&v->rnd); v->phm = v->ph[0];
            v->n1a = v->n1b = v->n2a = v->n2b = 0;
            v->hp_x = v->hp_y = 0;
            memset(v->fb, 0, sizeof v->fb); v->fb_dc = 0;
        }
        v->fade = 0.0f;
    }
}

static void voice_release(jp_t *s, voice_t *v)
{
    if (s->sustain) { v->held_by_pedal = 1; return; }
    v->gate = 0;
    if (v->ae.stage) v->ae.stage = 4;
    if (v->fe.stage) v->fe.stage = 4;
}

static int unison_n(const jp_t *s)
{
    if (!ch(s, P_UNISON)) return 1;
    if (ch(s, P_MONO)) return s->nvoice < 6 ? s->nvoice : 6;
    return 2;
}

static void play_on(jp_t *s, int note, float vel)
{
    int nu = unison_n(s);
    float det = u(s, P_UNI_DETUNE) * u(s, P_UNI_DETUNE) * 0.6f;
    float from = s->last_pitch;
    if (ch(s, P_MONO)) {
        /* mono: these voices (0..nu-1) play the newest key; LEGATO: no new envelope while a key is held */
        int legato = ch(s, P_LEGATO) && s->vo[0].on && s->vo[0].gate;
        for (int k = 0; k < nu; k++) {
            voice_t *v = &s->vo[k];
            float off = nu > 1 ? det * ((float)k / (float)(nu - 1) * 2.0f - 1.0f) : 0.0f;
            float pan = nu > 1 ? 0.8f * ((float)k / (float)(nu - 1) * 2.0f - 1.0f) : 0.0f;
            float cur = v->on ? v->pitch : from;
            voice_start(s, v, note, vel, off, pan, legato || ch(s, P_PORTA) ? cur : (float)note, !legato);
        }
        for (int k = nu; k < s->nvoice; k++) if (s->vo[k].on) voice_release(s, &s->vo[k]);
    } else {
        for (int k = 0; k < nu; k++) {
            voice_t *v = &s->vo[find_voice(s)];
            float off = nu > 1 ? (k ? det : -det) : 0.0f;
            float pan = nu > 1 ? (k ? 0.7f : -0.7f) : 0.0f;
            v->on = 0;   /* (a stolen voice starts anew) */
            voice_start(s, v, note, vel, off, pan, from, 1);
        }
    }
    s->last_pitch = (float)note;
}

static void play_off(jp_t *s, int note)
{
    if (ch(s, P_MONO)) {
        /* back to the key still held last, if one is */
        if (s->nstack > 0) {
            int top = s->stack[s->nstack - 1];
            if (top != note) {
                int nu = unison_n(s);
                for (int k = 0; k < nu; k++) {
                    voice_t *v = &s->vo[k];
                    if (v->on && v->gate) { v->target = (float)top; v->note = top; if (!ch(s, P_PORTA)) v->pitch = (float)top; }
                    else voice_start(s, v, top, s->stack_vel[s->nstack - 1], v->uni, v->pan, v->pitch, 1);
                }
                s->last_pitch = (float)top;
                return;
            }
        }
        for (int k = 0; k < s->nvoice; k++) if (s->vo[k].on && s->vo[k].gate && s->vo[k].note == note) voice_release(s, &s->vo[k]);
        return;
    }
    for (int i = 0; i < s->nvoice; i++) if (s->vo[i].on && s->vo[i].gate && s->vo[i].note == note) voice_release(s, &s->vo[i]);
}

static void stack_add(jp_t *s, int note, float vel)
{
    for (int i = 0; i < s->nstack; i++)
        if (s->stack[i] == note) { memmove(&s->stack[i], &s->stack[i + 1], sizeof(int) * (size_t)(s->nstack - i - 1)); memmove(&s->stack_vel[i], &s->stack_vel[i + 1], sizeof(float) * (size_t)(s->nstack - i - 1)); s->nstack--; break; }
    if (s->nstack < 128) { s->stack[s->nstack] = note; s->stack_vel[s->nstack] = vel; s->nstack++; }
}
static void stack_remove(jp_t *s, int note)
{
    for (int i = 0; i < s->nstack; i++)
        if (s->stack[i] == note) {
            memmove(&s->stack[i], &s->stack[i + 1], sizeof(int) * (size_t)(s->nstack - i - 1));
            memmove(&s->stack_vel[i], &s->stack_vel[i + 1], sizeof(float) * (size_t)(s->nstack - i - 1));
            s->nstack--;
            return;
        }
}

/* -------------------------------------------------------------------------------- arpeggio --- */
static int arp_sorted(const jp_t *s, int *out)
{
    int n = s->arp_n;
    for (int i = 0; i < n; i++) out[i] = s->arp_notes[i];
    if (ch(s, P_ARP_MODE) != AM_PLAYED)
        for (int i = 1; i < n; i++) { int x = out[i], j = i - 1; while (j >= 0 && out[j] > x) { out[j + 1] = out[j]; j--; } out[j + 1] = x; }
    return n;
}

static void arp_note_off(jp_t *s)
{
    if (s->arp_sounding) { play_off(s, s->arp_cur); s->arp_sounding = 0; }
}

static void arp_fire(jp_t *s, double now)
{
    const beat_t *bt = &BEATS[ch(s, P_ARP_BEAT)];
    int step = s->arp_step & 15;
    s->arp_shown = step;
    arp_note_off(s);
    float gate = bt->gate[step];
    int advance = (step % bt->adv) == 0;
    s->arp_step++;
    if (s->arp_n == 0) return;
    int list[128], n = arp_sorted(s, list);
    int oct = ch(s, P_ARP_RANGE) + 1, total = n * oct;
    if (advance) {
        switch (ch(s, P_ARP_MODE)) {
        case AM_DOWN: s->arp_pos = s->arp_pos <= 0 ? total - 1 : s->arp_pos - 1; break;
        case AM_UPDOWN:
            if (total <= 1) s->arp_pos = 0;
            else {
                s->arp_pos += s->arp_dir ? -1 : 1;
                if (s->arp_pos >= total) { s->arp_pos = total - 2; s->arp_dir = 1; }
                if (s->arp_pos < 0) { s->arp_pos = 1; s->arp_dir = 0; }
            }
            break;
        case AM_RANDOM: s->arp_pos = (int)(frand(&s->rnd) * (float)total); break;
        default: s->arp_pos = s->arp_pos + 1 >= total ? 0 : s->arp_pos + 1; break;
        }
    }
    if (s->arp_pos >= total || s->arp_pos < 0) s->arp_pos = 0;
    if (gate <= 0.0f) return;
    int note = list[s->arp_pos % n] + 12 * (s->arp_pos / n);
    if (note > 127) note = 127;
    float vel = s->arp_vel[s->arp_pos % n] * bt->vel[step];
    if (vel <= 0.0f) return;
    s->arp_cur = note;
    play_on(s, note, clampf(vel, 0.05f, 1.0f));
    s->arp_sounding = 1;
    s->arp_off_at = now + bt->step * gate;
}

/* (n samples on: steps fall due by the tempo - the host's place when it plays) */
static void arp_run(jp_t *s, int n)
{
    if (!ch(s, P_ARP_ON)) return;
    const beat_t *bt = &BEATS[ch(s, P_ARP_BEAT)];
    double bpm = jp_tempo(s);
    double beats = (double)n / s->sr * bpm / 60.0;
    double t0 = s->arp_t, t1 = t0 + beats;
    if (ch(s, P_ARP_SYNC) && s->playing && s->bpm > 0) {
        /* (follow the host's ppq; a jump re-places the steps) */
        if (!s->was_playing || fabs(s->ppq - s->last_ppq) > 0.5) { t0 = s->ppq; s->arp_step = (int)floor(s->ppq / bt->step); }
        else t0 = s->arp_t;
        t1 = t0 + beats;
    }
    s->was_playing = s->playing;
    s->last_ppq = s->ppq;
    if (s->arp_n == 0) { arp_note_off(s); s->arp_t = t1; s->arp_shown = -1; return; }
    if (s->arp_sounding && t1 >= s->arp_off_at) arp_note_off(s);
    /* the step's start (swing: every second one later) */
    double len = bt->step;
    long k0 = (long)floor(t0 / len), k1 = (long)floor(t1 / len);
    for (long k = k0; k <= k1; k++) {
        double at = (double)k * len + ((k & 1) ? bt->swing * len : 0.0);
        if (at >= t0 && at < t1) arp_fire(s, at);
    }
    if (s->arp_sounding && t1 >= s->arp_off_at) arp_note_off(s);
    s->arp_t = t1;
}

static void arp_key(jp_t *s, int note, float vel, int on)
{
    if (on) {
        if (s->arp_keys_down == 0 && (ch(s, P_ARP_HOLD) || s->arp_latched)) s->arp_n = 0;   /* (hold: a new chord) */
        s->arp_keys_down++;
        for (int i = 0; i < s->arp_n; i++) if (s->arp_notes[i] == note) return;
        if (s->arp_n == 0) {
            s->arp_pos = -1; s->arp_dir = 0;
            if (!(ch(s, P_ARP_SYNC) && s->playing && s->bpm > 0)) {
                /* (free: the first step at once) */
                const beat_t *bt = &BEATS[ch(s, P_ARP_BEAT)];
                s->arp_step = 0;
                s->arp_t = -1e-9;
                (void)bt;
            }
        }
        if (s->arp_n < 128) { s->arp_notes[s->arp_n] = note; s->arp_vel[s->arp_n] = vel; s->arp_n++; }
        s->arp_latched = ch(s, P_ARP_HOLD);
    } else {
        if (s->arp_keys_down > 0) s->arp_keys_down--;
        if (ch(s, P_ARP_HOLD)) return;
        for (int i = 0; i < s->arp_n; i++)
            if (s->arp_notes[i] == note) {
                memmove(&s->arp_notes[i], &s->arp_notes[i + 1], sizeof(int) * (size_t)(s->arp_n - i - 1));
                memmove(&s->arp_vel[i], &s->arp_vel[i + 1], sizeof(float) * (size_t)(s->arp_n - i - 1));
                s->arp_n--;
                break;
            }
    }
}

/* ------------------------------------------------------------------------------------ input --- */
static void jp_note_off_k(jp_t *s, int note);
static void jp_note_on_k(jp_t *s, int note, float vel)
{
    if (vel <= 0.0f) { jp_note_off_k(s, note); return; }
    note &= 127;
    vel = clampf(vel, 0.0f, 1.0f);
    if (ch(s, P_ARP_ON)) { arp_key(s, note, vel, 1); return; }
    stack_add(s, note, vel);
    play_on(s, note, vel);
}

static void jp_note_off_k(jp_t *s, int note)
{
    note &= 127;
    if (ch(s, P_ARP_ON)) { arp_key(s, note, 0, 0); return; }
    stack_remove(s, note);
    play_off(s, note);
}

void jp_pressure(jp_t *s, float v) { s->press = clampf(v, 0, 1); }
void jp_bend(jp_t *s, float v) { s->bend = clampf(v, -1, 1); }
void jp_modwheel(jp_t *s, float v) { s->wheel = clampf(v, 0, 1); }
void jp_brightness(jp_t *s, float v) { s->bright = clampf(v, 0, 1); }
void jp_sustain(jp_t *s, int on)
{
    s->sustain = on;
    if (!on)
        for (int i = 0; i < s->nvoice; i++)
            if (s->vo[i].on && s->vo[i].held_by_pedal) { s->vo[i].held_by_pedal = 0; voice_release(s, &s->vo[i]); }
}
/* ALL NOTES OFF (CC 123, what a host sends at stop and at a loop's end): the notes end the way
 * released keys do - the delay and the effects ring on. ALL SOUND OFF / panic is jp_all_off. */
void jp_notes_off(jp_t *s)
{
    s->sustain = 0;                          /* (first: a pedal still down must not hold the notes) */
    memset(s->kcount, 0, sizeof s->kcount);
    for (int i = 0; i < JP_MAXVOICE; i++)
        if (s->vo[i].on && s->vo[i].gate) { s->vo[i].held_by_pedal = 0; voice_release(s, &s->vo[i]); }
    s->nstack = 0; s->arp_n = 0; s->arp_sounding = 0; s->arp_keys_down = 0; s->arp_latched = 0;
}
void jp_all_off(jp_t *s)
{
    memset(s->kcount, 0, sizeof s->kcount);
    for (int i = 0; i < JP_MAXVOICE; i++) { s->vo[i].on = 0; s->vo[i].gate = 0; s->vo[i].ae.stage = 0; s->vo[i].ae.lvl = 0; }
    s->nstack = 0; s->arp_n = 0; s->arp_sounding = 0; s->arp_keys_down = 0; s->arp_latched = 0;
    s->sustain = 0;
    jp_fx_clear(&s->fx);
}

/* ---------------------------------------------------------------------------------- render --- */
/* the half-band low-pass (Kaiser window, ~75 dB): every second tap is 0, its middle 0.5 */
static double bessel0(double x) { double t = 1, a = 1; for (int k = 1; k < 30; k++) { t *= x / 2 / k * (x / 2 / k); a += t; } return a; }
static void half_band_make(jp_t *s)
{
    s->os = JP_OS >= 2 && s->sr < 64000.0f ? 2 : 1;
    double sum = 0, w[HB_N];
    for (int i = 0; i < HB_N; i++) {
        double d = 2 * i + 1, x = d / (2 * HB_N);
        w[i] = sin(3.14159265358979 * d / 2) / (3.14159265358979 * d) * bessel0(7.0 * sqrt(1 - x * x)) / bessel0(7.0);
        sum += 2 * w[i];
    }
    for (int i = 0; i < HB_N; i++) s->hb[i] = (float)(w[i] * 0.5 / sum);
    memset(s->hbm, 0, sizeof s->hbm);
}
static void half_band(jp_t *s, const float *bl, const float *br, float *l, float *r, int m)
{
    if (s->os == 1) { memcpy(l, bl, sizeof(float) * (size_t)m); memcpy(r, br, sizeof(float) * (size_t)m); return; }
    const float *in[2] = { bl, br }; float *out[2] = { l, r };
    const int H = 4 * HB_N;
    for (int c = 0; c < 2; c++) {
        float b[4 * HB_N + 2 * CHUNK];
        memcpy(b, s->hbm[c], sizeof(float) * (size_t)H);
        memcpy(b + H, in[c], sizeof(float) * (size_t)(2 * m));
        for (int i = 0; i < m; i++) {
            const float *x = b + 2 * i + 2 * HB_N + 1;      /* the middle: 2 HB_N - 1 behind the newest */
            float y = 0.5f * x[0];
            for (int k = 0; k < HB_N; k++) y += s->hb[k] * (x[2 * k + 1] + x[-(2 * k + 1)]);
            out[c][i] = y;
        }
        memcpy(s->hbm[c], b + 2 * m, sizeof(float) * (size_t)H);
    }
}

void jp_render(jp_t *s, float *l, float *r, int n)
{
    if (s->ostage_sr != s->sr) { swtd_out_init(&s->ostage, s->sr); s->ostage_sr = s->sr; }
    s->keyclock += (unsigned)n;
    int pos = 0;
    while (pos < n) {
        int m = n - pos < CHUNK ? n - pos : CHUNK;
        sm_run(s, m);
        float *L = l + pos, *R = r + pos, bl[CHUNK * 2], br[CHUNK * 2];
        for (int i = 0; i < m * s->os; i++) bl[i] = br[i] = 0.0f;
        arp_run(s, m);
        lfo_run(s, m);
        for (int vi = 0; vi < s->nvoice; vi++) if (s->vo[vi].on) voice_render(s, &s->vo[vi], bl, br, m);
        half_band(s, bl, br, L, R, m);
        float vol = u(s, P_VOLUME);
        vol = vol * vol * 1.1f;
        for (int i = 0; i < m; i++) { L[i] *= vol; R[i] *= vol; }
        jp_fx_run(&s->fx, s->v, jp_tempo(s), L, R, m);
        float pk = 0;
        for (int i = 0; i < m; i++) {
            float a = L[i], b = R[i];
            /* the output: soft past 0 dB */
            if (fabsf(a) > 0.95f || fabsf(b) > 0.95f) s->overload_t = 0.6f;
            swtd_out_tick(&s->ostage, &a, &b);  /* (as OBERBUERGERMEISTER: a limiter riding the gain, never distorted, never past -3 dBFS) */
            L[i] = a;
            R[i] = b;
            float q = fabsf(L[i]) > fabsf(R[i]) ? fabsf(L[i]) : fabsf(R[i]);
            if (q > pk) pk = q;
        }
        float dt = (float)m / s->sr;
        s->out_level = pk > s->out_level ? pk : s->out_level * expf(-dt * 3.0f);
        if (s->overload_t > 0) s->overload_t -= dt;
        pos += m;
    }
}

int jp_active(const jp_t *s) { int k = 0; for (int i = 0; i < s->nvoice; i++) k += s->vo[i].on; return k; }
float jp_level(const jp_t *s) { return s->out_level; }
int jp_overload(const jp_t *s) { return s->overload_t > 0.0f; }
int jp_arp_step(const jp_t *s) { return ch(s, P_ARP_ON) && s->arp_n > 0 ? s->arp_shown : -1; }
float jp_lfo_now(const jp_t *s, int l) { return l ? s->l2 : s->l1; }

/* the same note again before its end (a DAW's next chord sharing a note, its note-on before the old note-off): the key
   counts twice, and the old note-off does not cut the new note (in the arpeggio or a voice) */
void jp_note_on(jp_t *s, int note, float vel)
{
    if (vel <= 0.0f) { jp_note_off(s, note); return; }
    if (note < 0 || note > 127) { jp_note_on_k(s, note, vel); return; }
    int k_ = (note);
    if (s->kcount[k_] > 0) s->kagain[k_] = s->keyclock;
    if (s->kcount[k_] < 255) s->kcount[k_]++;
    jp_note_on_k(s, note, vel);
}
void jp_note_off(jp_t *s, int note)
{
    if (note < 0 || note > 127) { jp_note_off_k(s, note); return; }
    int k_ = (note);
    if (s->kcount[k_] > 1 && s->keyclock - s->kagain[k_] < 1024u) { s->kcount[k_]--; return; }
    s->kcount[k_] = 0;
    jp_note_off_k(s, note);
}

/* ------------------------------------------------------------------------------------ MPE --- */
void jp_mpe(jp_t *u, int on) { u->mpe = on ? 1 : 0; }
void jp_note_on_ch(jp_t *u, int note, float vel, int ch)
{
    u->note_ch = ch >= 0 && ch <= 16 ? ch : 0;
    jp_note_on(u, note, vel);
    u->note_ch = 0;                      /* (what the arp starts later is nobody's channel) */
}
void jp_bend_ch(jp_t *u, float x, int ch)
{
    if (!u->mpe || ch < 2 || ch > 16) { jp_bend(u, x); return; }
    u->ch_bend[ch] = x < -1 ? -1 : x > 1 ? 1 : x;
    for (int k = 0; k < JP_MAXVOICE; k++) if (u->vo[k].ch == ch) u->vo[k].mbend = u->ch_bend[ch];
}
void jp_pressure_ch(jp_t *u, float x, int ch)
{
    if (!u->mpe || ch < 2 || ch > 16) { jp_pressure(u, x); return; }
    u->ch_press[ch] = x < 0 ? 0 : x > 1 ? 1 : x;
    for (int k = 0; k < JP_MAXVOICE; k++) if (u->vo[k].ch == ch) u->vo[k].mpress = u->ch_press[ch];
}
void jp_slide(jp_t *u, int ch, float x)
{
    if (!u->mpe || ch < 2 || ch > 16) return;
    u->ch_slide[ch] = (x < 0 ? 0 : x > 1 ? 1 : x) - 0.5f;
    for (int k = 0; k < JP_MAXVOICE; k++) if (u->vo[k].ch == ch) u->vo[k].mslide = u->ch_slide[ch];
}

const float *jp_beat_gates(int b) { return BEATS[b < 0 ? 0 : b >= JP_NBEAT ? JP_NBEAT - 1 : b].gate; }
