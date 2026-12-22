/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* JP8888: a polyphonic synthesizer in the spirit of the Roland JP-8080 (its "Analog Modeling").
 *
 *   OSC 1      SUPER SAW (seven detuned saws: CTRL 1 the detune, CTRL 2 the mix of the six around the middle one),
 *              TRI MOD (three triangles, CTRL 1 their spread, CTRL 2 a phase modulation in them), NOISE (CTRL 1 its
 *              colour, CTRL 2 a resonance at the played note), FEEDBACK OSC (a saw fed back through a delay one cycle
 *              long: CTRL 1 the feedback, CTRL 2 the delay's length), SQUARE (CTRL 1 the pulse width, CTRL 2 PWM from
 *              LFO 1), SAW (CTRL 1 a virtual sync in it, CTRL 2 that sync from LFO 1), TRIANGLE (CTRL 1 a wavefolder,
 *              CTRL 2 the fold from LFO 1)
 *   OSC 2      SQUARE, SAW, TRIANGLE, NOISE (CTRL 1, CTRL 2 as OSC 1's); RANGE in semitones, FINE, SYNC to OSC 1
 *   common     RING (OSC 2 becomes OSC 1 x OSC 2), X-MOD (OSC 2 into OSC 1's frequency), BALANCE, the pitch's own
 *              envelope (ATTACK, DECAY, DEPTH), LFO 1 to the pitch, OSC SHIFT (whole octaves)
 *   filter     HPF / BPF / LPF at -12 or -24 dB, CUTOFF, RESONANCE, KEY FOLLOW, LFO 1, its envelope (A D S R, DEPTH,
 *              VELOCITY)
 *   amp        LEVEL, LFO 1 (tremolo), its envelope (A D S R, VELOCITY)
 *   LFOs       LFO 1: TRI SAW SQR S&H, RATE (or the host's tempo), FADE (in, after each key); LFO 2: a sine, RATE,
 *              its depth to the PITCH, the FILTER and the AMP
 *   voice      MONO, LEGATO, UNISON (with its DETUNE), PORTAMENTO, the bend's range
 *   arpeggio   UP, DOWN, UP & DOWN, RANDOM, AS PLAYED over 1..4 octaves, sixteen BEAT patterns (the step and the gate
 *              of each of its sixteen steps), its TEMPO or the host's, HOLD
 *   effects    TONE (bass, treble), MULTI-FX (the JP-8080's thirteen: super chorus slow / mid / fast / clear, flanger
 *              slow / deep / fast, deep phasing slow, jet phasing, twisting, freeze phase 1 / 2, distortion), DELAY
 *              (panning L>R, R>L, short, long; mono short, long; or the host's tempo), FEEDBACK, LEVEL
 *
 * One jp_t is one instance; parameters are floats: a knob 0..1 (shown 0..127, or -64..+63 when bipolar), a choice its
 * index, a switch 0 / 1. All calls from one thread (the audio thread). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    /* OSC 1 */
    P_O1_WAVE, P_O1_C1, P_O1_C2,
    /* OSC 2 */
    P_O2_WAVE, P_O2_SYNC, P_O2_RANGE, P_O2_FINE, P_O2_C1, P_O2_C2,
    /* osc common */
    P_RING, P_XMOD, P_BALANCE, P_P_LFO1, P_P_ENV, P_P_A, P_P_D, P_SHIFT,
    /* filter */
    P_F_TYPE, P_F_SLOPE, P_F_CUT, P_F_RES, P_F_KEY, P_F_LFO1, P_F_ENV, P_F_A, P_F_D, P_F_S, P_F_R, P_F_VEL,
    /* amp */
    P_A_LEVEL, P_A_LFO1, P_A_A, P_A_D, P_A_S, P_A_R, P_A_VEL,
    /* LFOs */
    P_L1_WAVE, P_L1_RATE, P_L1_FADE, P_L1_SYNC,
    P_L2_RATE, P_L2_PITCH, P_L2_FILTER, P_L2_AMP,
    /* voice */
    P_MONO, P_LEGATO, P_UNISON, P_UNI_DETUNE, P_PORTA, P_PORTA_TIME, P_BEND, P_WHEEL_LFO, P_AT_CUT,
    /* effects */
    P_BASS, P_TREBLE, P_MFX_TYPE, P_MFX_LEVEL, P_DLY_TYPE, P_DLY_TIME, P_DLY_SYNC, P_DLY_FB, P_DLY_LEVEL,
    /* arpeggio */
    P_ARP_ON, P_ARP_HOLD, P_ARP_MODE, P_ARP_RANGE, P_ARP_BEAT, P_ARP_TEMPO, P_ARP_SYNC,
    /* VCM: each voice card its own small character (0: off) */
    P_VCM,
    /* the instrument (not the patch's) */
    P_VOICES, P_TUNE, P_VOLUME,
    JP_NPARAM
};
#define P_INSTRUMENT P_VOICES

/* -------------------------------------------------------------------------- the parameters --- */
enum { PK_UNI, PK_BI, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *id;                      /* stable (the host's, the patch files'): "o1_wave" */
    const char *name;                    /* "OSC 1 WAVEFORM" */
    const char *display;                 /* the display's words: "Osc1 Waveform" */
    uint8_t kind, count;                 /* count: a choice's choices */
    float def;                           /* INIT's value */
    const char *const *choice;
} jp_param_t;
const jp_param_t *jp_param_info(int p);
float jp_param_max(int p);               /* 1 for a knob or a switch, count - 1 for a choice */
int jp_param_find(const char *id);       /* -1: none */
const float *jp_beat_gates(int beat);    /* the arpeggio's beat pattern: 16 steps, each its length (0: rest) */
#define JP_LAWS 2                        /* what a knob's position means: 2 since the knobs follow the original's */
void jp_upgrade_values(float *v);        /* all JP_NPARAM values of a sound saved under 1 (to 1.4): as near as it gets under 2 */
void jp_value_text(int p, float v, char *out, int len);
static inline int jp_u127(float v) { int i = (int)(v * 127.0f + 0.5f); return i < 0 ? 0 : i > 127 ? 127 : i; }
static inline float jp_from127(int i) { return (float)i / 127.0f; }
static inline float jp_bip(float v) { return (float)(jp_u127(v) - 64) / 64.0f; }      /* -1 .. +0.984 */
static inline float jp_from_bip(int i) { return (float)(i + 64) / 127.0f; }

/* the choices */
enum { W1_SUPERSAW, W1_TRIMOD, W1_NOISE, W1_FEEDBACK, W1_SQUARE, W1_SAW, W1_TRI, NW1 };
enum { W2_SQUARE, W2_SAW, W2_TRI, W2_NOISE, NW2 };
enum { FT_HPF, FT_BPF, FT_LPF };
enum { FS_12, FS_24 };
enum { LW_TRI, LW_SAW, LW_SQR, LW_SH };
enum { MFX_CHO_SLOW, MFX_CHO_MID, MFX_CHO_FAST, MFX_CHO_CLEAR, MFX_FL_SLOW, MFX_FL_DEEP, MFX_FL_FAST, MFX_PH_DEEP,
       MFX_PH_JET, MFX_TWIST, MFX_FREEZE1, MFX_FREEZE2, MFX_DIST, NMFX };
enum { DT_PAN_LR, DT_PAN_RL, DT_PAN_SHORT, DT_PAN_LONG, DT_MONO_SHORT, DT_MONO_LONG, NDT };
enum { AM_UP, AM_DOWN, AM_UPDOWN, AM_RANDOM, AM_PLAYED, NAM };
#define JP_NBEAT 16
#define JP_NSYNC 16                      /* the tempo divisions (Off first) */
extern const float JP_SYNC_BEATS[JP_NSYNC];

/* -------------------------------------------------------------------------------- the engine --- */
#define JP_MAXVOICE 16
typedef struct jp jp_t;
jp_t *jp_new(float sample_rate);
void jp_free(jp_t *u);
void jp_set_rate(jp_t *u, float sample_rate);      /* (silences) */
void jp_param(jp_t *u, int p, float v);
float jp_get(const jp_t *u, int p);
void jp_transport(jp_t *u, double bpm, double ppq, int playing);   /* each block, from the host (bpm 0: none) */

void jp_note_on(jp_t *u, int note, float vel);     /* vel 0..1 */
void jp_note_off(jp_t *u, int note);
void jp_pressure(jp_t *u, float v);                /* channel aftertouch 0..1 */
void jp_bend(jp_t *u, float v);                    /* -1..1 */
void jp_modwheel(jp_t *u, float v);
void jp_brightness(jp_t *u, float v);              /* CC 74, 0..1: moves the cutoff around the knob (0.5: none) */
void jp_sustain(jp_t *u, int on);
void jp_all_off(jp_t *u);
void jp_notes_off(jp_t *u);
void jp_render(jp_t *u, float *l, float *r, int n);

/* for the panel */
int jp_active(const jp_t *u);                      /* the voices sounding */
float jp_level(const jp_t *u);                     /* the output's level (peak, falling) */
int jp_overload(const jp_t *u);                    /* the output clipped lately */
int jp_arp_step(const jp_t *u);                    /* the arpeggio's step in its beat pattern (-1: off) */
float jp_lfo_now(const jp_t *u, int l);            /* LFO 1 / 2, -1..1 */
float jp_tempo(const jp_t *u);                     /* the tempo the arpeggio and the synced LFO / delay follow */


/* MPE: with it on, channels 2..16 are the notes' own - a note's bend (48 semitones), pressure and slide (CC 74) come
   on its channel; channel 1 stays for everything */
void jp_mpe(jp_t *u, int on);
void jp_note_on_ch(jp_t *u, int note, float vel, int ch);   /* ch: 1..16 (0: none) */
void jp_bend_ch(jp_t *u, float v, int ch);
void jp_pressure_ch(jp_t *u, float v, int ch);
void jp_slide(jp_t *u, int ch, float v);

#ifdef __cplusplus
}
#endif
