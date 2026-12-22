/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The parameters: one table, built once. Each: its stable id, its name for the host, its words on the display, its
 * kind, its default (INIT PATCH), its choices. And the texts the display shows. */
#include "jp.h"
#include "jp_law.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const OFFON[] = { "Off", "On" };
static const char *const W1[] = { "Super Saw", "Tri Mod", "Noise", "Feedback Osc", "Square", "Saw", "Triangle" };
static const char *const W2[] = { "Square", "Saw", "Triangle", "Noise" };
static const char *const FTYPE[] = { "HPF", "BPF", "LPF" };
static const char *const FSLOPE[] = { "-12dB", "-24dB" };
static const char *const LWAVE[] = { "Tri", "Saw", "Square", "S&H" };
static const char *const MFX[] = { "S.Chorus Slow", "S.Chorus Mid", "S.Chorus Fast", "S.Chorus Clear", "Flanger Slow",
                                   "Flanger Deep", "Flanger Fast", "Deep Phasing", "Jet Phasing", "Twisting",
                                   "Freeze Phase 1", "Freeze Phase 2", "Distortion" };
static const char *const DTYPE[] = { "Panning L>R", "Panning R>L", "Panning Short", "Panning Long", "Mono Short", "Mono Long" };
static const char *const AMODE[] = { "Up", "Down", "Up&Down", "Random", "As Played" };
static const char *const ARANGE[] = { "1 Oct", "2 Oct", "3 Oct", "4 Oct" };
static const char *const ABEAT[JP_NBEAT] = { "1/4", "1/6", "1/8", "1/12", "1/16", "1/32", "Swing 16", "Dotted 8", "Offbeat 8",
                                             "Gallop", "Trance Gate", "Seq A", "Seq B", "Echo", "Accent 16", "Stutter" };
static const char *const SYNCS[JP_NSYNC] = { "Off", "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4",
                                             "1/2T", "1/4.", "1/2", "1 bar", "2 bars", "4 bars" };
const float JP_SYNC_BEATS[JP_NSYNC] = { 0, 1.0f / 8, 1.0f / 6, 1.0f / 4, 1.0f / 3, 3.0f / 8, 1.0f / 2, 2.0f / 3, 3.0f / 4, 1,
                                        4.0f / 3, 1.5f, 2, 4, 8, 16 };
static const char *const VOICES[] = { "4", "6", "8", "10", "12", "16" };
static const char *SEMIS[49], *SHIFTS[5], *BENDS[25];
static char semi_txt[49][8], shift_txt[5][8], bend_txt[25][8];

static jp_param_t table[JP_NPARAM];
static int built = 0;
#define MID (64.0f / 127.0f)

static void set(int p, const char *id, const char *name, const char *display, int kind, float def, const char *const *ch, int count)
{
    table[p].id = id; table[p].name = name; table[p].display = display;
    table[p].kind = (uint8_t)kind; table[p].def = def; table[p].choice = ch; table[p].count = (uint8_t)count;
}
#define UNI(p, id, nm, ds, d) set(p, id, nm, ds, PK_UNI, d, 0, 0)
#define BI(p, id, nm, ds, d) set(p, id, nm, ds, PK_BI, jp_from_bip(d), 0, 0)
#define CH(p, id, nm, ds, c, d) set(p, id, nm, ds, PK_CHOICE, d, c, (int)(sizeof c / sizeof c[0]))
#define CHN(p, id, nm, ds, c, n, d) set(p, id, nm, ds, PK_CHOICE, d, c, n)
#define SW(p, id, nm, ds, d) set(p, id, nm, ds, PK_SWITCH, d, OFFON, 2)

static void build(void)
{
    if (built) return;
    for (int i = 0; i < 49; i++) { snprintf(semi_txt[i], 8, "%+d", i - 24); SEMIS[i] = semi_txt[i]; }
    snprintf(semi_txt[24], 8, "0");
    for (int i = 0; i < 5; i++) { snprintf(shift_txt[i], 8, "%+d Oct", i - 2); SHIFTS[i] = shift_txt[i]; }
    snprintf(shift_txt[2], 8, "0 Oct");
    for (int i = 0; i < 25; i++) { snprintf(bend_txt[i], 8, "%d", i); BENDS[i] = bend_txt[i]; }

    CH(P_O1_WAVE, "o1_wave", "OSC 1 WAVEFORM", "Osc1 Waveform", W1, W1_SUPERSAW);
    UNI(P_O1_C1, "o1_ctrl1", "OSC 1 CONTROL 1", "Osc1 Control 1", 0.45f);
    UNI(P_O1_C2, "o1_ctrl2", "OSC 1 CONTROL 2", "Osc1 Control 2", 0.6f);
    CH(P_O2_WAVE, "o2_wave", "OSC 2 WAVEFORM", "Osc2 Waveform", W2, W2_SAW);
    SW(P_O2_SYNC, "o2_sync", "OSC 2 SYNC", "Osc2 Sync", 0);
    CHN(P_O2_RANGE, "o2_range", "OSC 2 RANGE", "Osc2 Range", SEMIS, 49, 24);
    BI(P_O2_FINE, "o2_fine", "OSC 2 FINE", "Osc2 Fine", 0);
    UNI(P_O2_C1, "o2_ctrl1", "OSC 2 CONTROL 1", "Osc2 Control 1", 0.0f);
    UNI(P_O2_C2, "o2_ctrl2", "OSC 2 CONTROL 2", "Osc2 Control 2", 0.0f);

    SW(P_RING, "ring", "RING MOD", "Ring Mod", 0);
    UNI(P_XMOD, "xmod", "CROSS MOD DEPTH", "Cross Mod Depth", 0.0f);
    BI(P_BALANCE, "balance", "OSC BALANCE", "Osc Balance", -64);
    BI(P_P_LFO1, "p_lfo1", "PITCH LFO 1 DEPTH", "Pitch LFO1 Depth", 0);
    BI(P_P_ENV, "p_env", "PITCH ENV DEPTH", "Pitch Env Depth", 0);
    UNI(P_P_A, "p_env_a", "PITCH ENV ATTACK", "Pitch Env Attack", 0.0f);
    UNI(P_P_D, "p_env_d", "PITCH ENV DECAY", "Pitch Env Decay", 0.35f);
    CHN(P_SHIFT, "osc_shift", "OSC SHIFT", "Osc Shift", SHIFTS, 5, 2);

    CH(P_F_TYPE, "f_type", "FILTER TYPE", "Filter Type", FTYPE, FT_LPF);
    CH(P_F_SLOPE, "f_slope", "FILTER SLOPE", "Filter Slope", FSLOPE, FS_24);
    UNI(P_F_CUT, "f_cutoff", "CUTOFF", "Cutoff Freq", 1.0f);
    UNI(P_F_RES, "f_reso", "RESONANCE", "Resonance", 0.0f);
    BI(P_F_KEY, "f_key", "KEY FOLLOW", "Key Follow", 0);
    BI(P_F_LFO1, "f_lfo1", "FILTER LFO 1 DEPTH", "Filter LFO1 Depth", 0);
    BI(P_F_ENV, "f_env", "FILTER ENV DEPTH", "Filter Env Depth", 0);
    UNI(P_F_A, "f_env_a", "FILTER ENV ATTACK", "Filter Env Attack", 0.0f);
    UNI(P_F_D, "f_env_d", "FILTER ENV DECAY", "Filter Env Decay", 0.5f);
    UNI(P_F_S, "f_env_s", "FILTER ENV SUSTAIN", "Filter Env Sustain", 1.0f);
    UNI(P_F_R, "f_env_r", "FILTER ENV RELEASE", "Filter Env Release", 0.35f);
    UNI(P_F_VEL, "f_vel", "FILTER ENV VELOCITY", "Filter Velocity", 0.0f);

    UNI(P_A_LEVEL, "a_level", "AMP LEVEL", "Amp Level", 0.8f);
    BI(P_A_LFO1, "a_lfo1", "AMP LFO 1 DEPTH", "Amp LFO1 Depth", 0);
    UNI(P_A_A, "a_env_a", "AMP ENV ATTACK", "Amp Env Attack", 0.0f);
    UNI(P_A_D, "a_env_d", "AMP ENV DECAY", "Amp Env Decay", 0.5f);
    UNI(P_A_S, "a_env_s", "AMP ENV SUSTAIN", "Amp Env Sustain", 1.0f);
    UNI(P_A_R, "a_env_r", "AMP ENV RELEASE", "Amp Env Release", 0.3f);
    UNI(P_A_VEL, "a_vel", "AMP VELOCITY", "Amp Velocity", 0.0f);

    CH(P_L1_WAVE, "l1_wave", "LFO 1 WAVEFORM", "LFO1 Waveform", LWAVE, LW_TRI);
    UNI(P_L1_RATE, "l1_rate", "LFO 1 RATE", "LFO1 Rate", 0.55f);
    UNI(P_L1_FADE, "l1_fade", "LFO 1 FADE", "LFO1 Fade", 0.0f);
    CH(P_L1_SYNC, "l1_sync", "LFO 1 TEMPO SYNC", "LFO1 Tempo Sync", SYNCS, 0);
    UNI(P_L2_RATE, "l2_rate", "LFO 2 RATE", "LFO2 Rate", 0.6f);
    BI(P_L2_PITCH, "l2_pitch", "LFO 2 PITCH DEPTH", "LFO2 Pitch Depth", 0);
    BI(P_L2_FILTER, "l2_filter", "LFO 2 FILTER DEPTH", "LFO2 Filter Depth", 0);
    BI(P_L2_AMP, "l2_amp", "LFO 2 AMP DEPTH", "LFO2 Amp Depth", 0);

    SW(P_MONO, "mono", "MONO", "Mono", 0);
    SW(P_LEGATO, "legato", "LEGATO", "Legato", 0);
    SW(P_UNISON, "unison", "UNISON", "Unison", 0);
    UNI(P_UNI_DETUNE, "uni_detune", "UNISON DETUNE", "Unison Detune", 0.3f);
    SW(P_PORTA, "porta", "PORTAMENTO", "Portamento", 0);
    UNI(P_PORTA_TIME, "porta_time", "PORTAMENTO TIME", "Porta Time", 0.35f);
    CHN(P_BEND, "bend", "BEND RANGE", "Bend Range", BENDS, 25, 2);
    UNI(P_WHEEL_LFO, "wheel_lfo", "MOD WHEEL VIBRATO", "ModWheel Vibrato", 0.35f);
    BI(P_AT_CUT, "at_cutoff", "AFTERTOUCH CUTOFF", "AfterT Cutoff", 0);

    BI(P_BASS, "bass", "TONE BASS", "Tone Bass", 0);
    BI(P_TREBLE, "treble", "TONE TREBLE", "Tone Treble", 0);
    CH(P_MFX_TYPE, "mfx_type", "MULTI-FX TYPE", "Multi-FX Type", MFX, MFX_CHO_SLOW);
    UNI(P_MFX_LEVEL, "mfx_level", "MULTI-FX LEVEL", "Multi-FX Level", 0.0f);
    CH(P_DLY_TYPE, "dly_type", "DELAY TYPE", "Delay Type", DTYPE, DT_PAN_LR);
    UNI(P_DLY_TIME, "dly_time", "DELAY TIME", "Delay Time", 0.5f);
    CH(P_DLY_SYNC, "dly_sync", "DELAY TEMPO SYNC", "Delay Tempo Sync", SYNCS, 0);
    UNI(P_DLY_FB, "dly_fb", "DELAY FEEDBACK", "Delay Feedback", 0.35f);
    UNI(P_DLY_LEVEL, "dly_level", "DELAY LEVEL", "Delay Level", 0.0f);

    SW(P_ARP_ON, "arp_on", "ARPEGGIO", "Arpeggio", 0);
    SW(P_ARP_HOLD, "arp_hold", "ARPEGGIO HOLD", "Arp Hold", 0);
    CH(P_ARP_MODE, "arp_mode", "ARPEGGIO MODE", "Arp Mode", AMODE, AM_UP);
    CH(P_ARP_RANGE, "arp_range", "ARPEGGIO RANGE", "Arp Range", ARANGE, 0);
    CH(P_ARP_BEAT, "arp_beat", "ARPEGGIO BEAT", "Arp Beat Pattern", ABEAT, 4);
    UNI(P_ARP_TEMPO, "arp_tempo", "ARPEGGIO TEMPO", "Arp Tempo", 0.4646f);   /* 120 BPM */
    SW(P_ARP_SYNC, "arp_sync", "HOST TEMPO", "Host Tempo Sync", 1);
    UNI(P_VCM, "vcm", "VCM", "VCM", 0.0f);

    CH(P_VOICES, "voices", "VOICES", "Voices", VOICES, 3);
    BI(P_TUNE, "tune", "MASTER TUNE", "Master Tune", 0);
    UNI(P_VOLUME, "volume", "MASTER VOLUME", "Master Volume", 0.8f);
    built = 1;
}

const jp_param_t *jp_param_info(int p)
{
    build();
    return p >= 0 && p < JP_NPARAM ? &table[p] : 0;
}
float jp_param_max(int p)
{
    const jp_param_t *d = jp_param_info(p);
    if (!d) return 1.0f;
    return d->kind == PK_CHOICE ? (float)(d->count - 1) : 1.0f;
}
int jp_param_find(const char *id)
{
    build();
    for (int i = 0; i < JP_NPARAM; i++) if (strcmp(table[i].id, id) == 0) return i;
    return -1;
}

/* the tempo knob: 20 .. 250 BPM */
float jp_tempo_of(float v) { return 20.0f + v * 230.0f; }

void jp_value_text(int p, float v, char *out, int len)
{
    const jp_param_t *d = jp_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "-"); return; }
    if (d->kind == PK_CHOICE || d->kind == PK_SWITCH) {
        int i = (int)lrintf(v);
        if (i < 0) i = 0;
        if (i >= d->count) i = d->count - 1;
        snprintf(out, (size_t)len, "%s", d->choice[i]);
        return;
    }
    if (p == P_ARP_TEMPO) { snprintf(out, (size_t)len, "%d BPM", (int)lrintf(jp_tempo_of(v))); return; }
    if (p == P_O2_FINE) { snprintf(out, (size_t)len, "%+d cent", (int)lrintf(jp_bip(v) * 50.0f)); return; }
    if (p == P_TUNE) { snprintf(out, (size_t)len, "%.1f Hz", 440.0 * pow(2.0, jp_bip(v) * 50.0 / 1200.0)); return; }
    if (p == P_BALANCE) {
        int b = jp_u127(v) - 64;
        if (b == -64) snprintf(out, (size_t)len, "Osc1");
        else if (b == 63) snprintf(out, (size_t)len, "Osc2");
        else snprintf(out, (size_t)len, "%+d", b);
        return;
    }
    if (d->kind == PK_BI) { int b = jp_u127(v) - 64; snprintf(out, (size_t)len, b == 0 ? "0" : "%+d", b); return; }
    snprintf(out, (size_t)len, "%d", jp_u127(v));
}

/* ------------------------------------------------------------------ sounds from before (to 1.4) --- */
/* Those knobs had laws of our own; here each is turned to where the new law does what the old one did. */
static float lim01(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
static float tau_of(float v, float per) { return jp_law_inv(jp_tau, (0.0008f + 9.5f * v * v * v) / per); }
/* a bipolar depth: the old one was x |x| of its range; f: the old range by the new */
static float depth_of(float v, float f)
{
    float x = jp_bip(v), y = fabsf(x);
    if (y < 0.004f) return v;
    y = jp_law_inv(jp_depth, lim01(y * y * f));
    return (64.0f + (x < 0 ? -64.0f : 63.0f) * y) / 127.0f;
}
static float bip_to01(float x) { return (64.0f + (x < 0 ? 64.0f : 63.0f) * (x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x)) / 127.0f; }

void jp_upgrade_values(float *v)
{
    static const int RISE[] = { P_P_A, P_F_A, P_A_A, P_L1_FADE }, FALL[] = { P_P_D, P_F_D, P_F_R, P_A_D, P_A_R };
    for (int i = 0; i < 4; i++) v[RISE[i]] = v[RISE[i]] <= 0.0f ? 0.0f : tau_of(v[RISE[i]], 1.61f);
    for (int i = 0; i < 5; i++) v[FALL[i]] = tau_of(v[FALL[i]], 5.0f);
    v[P_L1_RATE] = jp_law_inv(jp_lfo1_hz, 0.05f * powf(1000.0f, v[P_L1_RATE]));
    v[P_L2_RATE] = jp_law_inv(jp_lfo2_hz, 0.05f * powf(600.0f, v[P_L2_RATE]));
    v[P_P_LFO1] = depth_of(v[P_P_LFO1], 12.0f / JP_LFO_ST);
    v[P_L2_PITCH] = depth_of(v[P_L2_PITCH], 12.0f / JP_LFO_ST);
    v[P_P_ENV] = depth_of(v[P_P_ENV], 48.0f / JP_PENV_ST);
    v[P_F_LFO1] = depth_of(v[P_F_LFO1], 2.0f);
    v[P_L2_FILTER] = depth_of(v[P_L2_FILTER], 2.0f);
    v[P_F_ENV] = depth_of(v[P_F_ENV], 8.0f / JP_FENV_OCT);
    v[P_A_LFO1] = depth_of(v[P_A_LFO1], 1.0f);
    v[P_L2_AMP] = depth_of(v[P_L2_AMP], 1.0f);
    {   /* cutoff: 16 .. 136 as a note; the middle of the new one is 550 Hz (note 72.86) */
        float r = v[P_F_RES], k = 2.0f - 1.98f * r * (0.4f + 0.6f * r), q = 1.0f / k;
        v[P_F_CUT] = lim01((64.0f + JP_STEPS_OCT * (16.0f + 120.0f * v[P_F_CUT] - 72.86f) / 12.0f) / 127.0f);
        /* resonance: the peak as high (24 dB: two sections now, turned down by the first) */
        if (lrintf(v[P_F_SLOPE]) == FS_24) q *= 0.8f;
        v[P_F_RES] = jp_law_inv(jp_q, q);
    }
    { float f = jp_bip(v[P_F_KEY]); if (f > 0) v[P_F_KEY] = bip_to01(f * 0.5f); }
    {   /* balance: a cosine and a sine before, both full in the middle now; the level squared before */
        float b = 0.5f * (jp_bip(v[P_BALANCE]) + 1.0f), c = cosf(b * 1.5707963f), s = sinf(b * 1.5707963f), m = c > s ? c : s;
        v[P_BALANCE] = bip_to01(c > s ? s / c - 1.0f : 1.0f - c / s);
        v[P_A_LEVEL] = v[P_A_LEVEL] * v[P_A_LEVEL] * m;
        /* (the plain waves were pushed harder than the SUPER SAW; a resonance takes the rest down now) */
        if (lrintf(v[P_O1_WAVE]) != W1_SUPERSAW || c < s) v[P_A_LEVEL] *= 1.35f;
        if (lrintf(v[P_F_SLOPE]) == FS_24) v[P_A_LEVEL] *= powf(jp_q(v[P_F_RES]) / JP_Q0, 0.7f);
        v[P_A_LEVEL] = lim01(v[P_A_LEVEL]);
    }
    /* the waves' two controls */
    switch ((int)lrintf(v[P_O1_WAVE])) {
    case W1_TRIMOD: v[P_O1_C2] *= 0.6f; break;
    case W1_NOISE: v[P_O1_C1] = lim01(1.0f + 10.6f * log2f(0.02f + 0.98f * v[P_O1_C1] * v[P_O1_C1]) / 127.0f); v[P_O1_C2] *= 0.45f; break;
    case W1_FEEDBACK: { float a = v[P_O1_C1]; v[P_O1_C1] = v[P_O1_C2]; v[P_O1_C2] = a; break; }
    case W1_SAW:
        /* (its CTRL 1 was a sync of its own: OSC 2 does that, if it is free) */
        if (v[P_O1_C1] > 0.03f && jp_u127(v[P_BALANCE]) == 0 && v[P_RING] < 0.5f && v[P_XMOD] <= 0.0f) {
            v[P_O2_WAVE] = W2_SAW; v[P_O2_SYNC] = 1.0f; v[P_BALANCE] = 1.0f;
            v[P_O2_RANGE] = 24.0f + (float)lrintf(12.0f * log2f(fminf(4.0f, 1.0f + 7.0f * v[P_O1_C1])));
            v[P_O2_FINE] = 64.0f / 127.0f; v[P_O2_C1] = 0.0f; v[P_O2_C2] = v[P_O1_C2];
            v[P_O1_C1] = 0.258f; v[P_O1_C2] = 0.0f;
        } else v[P_O1_C1] = 0.258f + 0.742f * v[P_O1_C1];
        break;
    default: break;
    }
    switch ((int)lrintf(v[P_O2_WAVE])) {
    case W2_NOISE: v[P_O2_C1] = lim01(1.0f + 10.6f * log2f(0.02f + 0.98f * v[P_O2_C1] * v[P_O2_C1]) / 127.0f); v[P_O2_C2] = 0.0f; break;
    case W2_SAW: v[P_O2_C1] = 0.258f + 0.742f * v[P_O2_C1]; break;
    default: break;
    }
    v[P_XMOD] = lim01(v[P_XMOD] * v[P_XMOD] * 6.0f * 262.0f / (69.0f * 127.0f));     /* (as deep at middle C) */
    {   /* tone: +-12 dB before */
        float b = jp_bip(v[P_BASS]), t = jp_bip(v[P_TREBLE]), g;
        g = powf(10.0f, 0.6f * b); v[P_BASS] = bip_to01(b > 0 ? (1.0f - 1.0f / g) / 0.95f : (g - 1.0f) / 0.97f);
        g = (powf(10.0f, 0.6f * fabsf(t)) - 1.0f) / 4.5f; v[P_TREBLE] = bip_to01(t < 0 ? -g : g);
    }
    if (lrintf(v[P_MFX_TYPE]) <= MFX_FREEZE2) v[P_MFX_LEVEL] = sqrtf(0.7f * v[P_MFX_LEVEL]);
}
