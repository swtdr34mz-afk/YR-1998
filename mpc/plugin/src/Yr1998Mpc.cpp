// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 swtdr34mz (YR-1998)
//
// YR-1998 for the MPC: the same engine as the VST3 (dsp/), hosted by the MPC Plugin SDK's framework (mpc_plugin.h).
// mpc/build.py copies the engine beside this file (its C as C++) before the SDK builds it.
//
// Parameters (their ids never change; new ones only at the end):
//   0        VOLUME (the engine's P_VOLUME; the host nudges parameter 0 on every prepare: harmless, it glides)
//   1..      every other parameter of the engine, in the engine's order (dsp/jp.h), ids as the VST3's ("o1_wave")
//   then     INIT (a press: the patch back to Init Patch; voices, tune and volume stay)
//
// MIDI in: notes and velocity, pitch bend, channel pressure, CC 1 mod wheel, CC 64 sustain, CC 74 brightness,
// CC 120 all sound off, CC 121 reset controllers, CC 123 all notes off. Tempo and position: the MPC's (arpeggio,
// LFO and delay sync).

#include "mpc_plugin.h"

#include "jp.h"
#include "presets.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {

inline int mpcIndex(int p) { return p == P_VOLUME ? 0 : p < P_VOLUME ? p + 1 : p; }
inline int engineIndex(int i) { return i == 0 ? P_VOLUME : i <= P_VOLUME ? i - 1 : i; }
constexpr int kInit = JP_NPARAM, kNumParams = JP_NPARAM + 1;

/* the MPC's names: 12 characters at most, each its own (in the engine's order) */
const char *const SHORT[JP_NPARAM] = {
    "OSC1 Wave", "OSC1 Ctrl 1", "OSC1 Ctrl 2", "OSC2 Wave", "OSC2 Sync", "OSC2 Range", "OSC2 Fine", "OSC2 Ctrl 1",
    "OSC2 Ctrl 2", "Ring Mod", "Cross Mod", "Osc Balance", "Pitch LFO1", "Pitch Env", "P.Env Atk", "P.Env Dec",
    "Osc Shift", "Filter Type", "Filter Slope", "Cutoff", "Resonance", "Key Follow", "Filt LFO1", "Filt Env",
    "F.Env Atk", "F.Env Dec", "F.Env Sus", "F.Env Rel", "Filt Velo", "Amp Level", "Amp LFO1", "Amp Attack",
    "Amp Decay", "Amp Sustain", "Amp Release", "Amp Velo", "LFO1 Wave", "LFO1 Rate", "LFO1 Fade", "LFO1 Sync",
    "LFO2 Rate", "LFO2 Pitch", "LFO2 Filter", "LFO2 Amp", "Mono", "Legato", "Unison", "Uni Detune", "Portamento",
    "Porta Time", "Bend Range", "MW Vibrato", "AT Cutoff", "Tone Bass", "Tone Treble", "FX Type", "FX Level",
    "Delay Type", "Delay Time", "Delay Sync", "Delay Fdbk", "Delay Level", "Arpeggio", "Arp Hold", "Arp Mode",
    "Arp Range", "Arp Pattern", "Arp Tempo", "Host Sync", "VCM", "Voices", "Master Tune", "Volume" };

/* a value's text in 12 characters ("S.Chorus Clear" -> "Chorus Clear") */
std::string fit(std::string s)
{
    static const char *const swap[][2] = { { "S.Chorus ", "Chorus " }, { "Freeze Phase", "Freeze Ph" },
                                           { "Panning ", "Pan " }, { "Deep Phasing", "Deep Phase" } };
    for (auto &w : swap) {
        auto at = s.find(w[0]);
        if (at != std::string::npos) s.replace(at, std::strlen(w[0]), w[1]);
    }
    if (s.size() > 12) s.resize(12);
    return s;
}

/* the voices a new instance starts with: the MPC's ARM is no desktop (4 6 8 10 12 16) */
#if defined(__arm__)
constexpr int kVoicesDefault = 1;        /* 6 on the 32-bit MPCs */
#else
constexpr int kVoicesDefault = 2;        /* 8 */
#endif

class Yr1998Mpc : public mpc::Plugin
{
public:
    Yr1998Mpc() : mpc::Plugin(makeInfo())
    {
        for (int i = 0; i < JP_NPARAM; i++) {
            int p = engineIndex(i);
            const jp_param_t *d = jp_param_info(p);
            float def = p == P_VOICES ? (float)kVoicesDefault : d->def;
            if (d->kind == PK_CHOICE) {
                std::vector<std::string> ch;
                for (int k = 0; k < d->count; k++) ch.push_back(fit(d->choice[k]));
                addParam(mpc::choiceParam(d->id, SHORT[p], ch, (int)def));
            } else if (d->kind == PK_SWITCH) {
                addParam(mpc::boolParam(d->id, SHORT[p], def > 0.5f));
            } else {
                addParam(mpc::floatParam(d->id, SHORT[p], 0.0f, 1.0f, def, "", 2));
            }
        }
        addParam(mpc::boolParam("init", "Init", false));

        /* the factory patches as the MPC's programs (the instrument's own settings as they start) */
        /* the INIT PATCH and the three SIGNATURE sounds, then the old bank (the MPC keeps no preset folder) */
        for (int k = 0; k < JP_NPRESETS + JP_NLEGACY; k++) {
            float v[JP_NPARAM];
            if (k < JP_NPRESETS) jp_preset_values(k, v); else jp_legacy_values(k - JP_NPRESETS, v);
            std::vector<float> pv((size_t)kNumParams, 0.0f);
            for (int p = 0; p < JP_NPARAM; p++)
                pv[(size_t)mpcIndex(p)] = !keptOnProgram(p) ? v[p] : p == P_VOICES ? (float)kVoicesDefault : jp_param_info(p)->def;
            addProgram(k < JP_NPRESETS ? JP_PRESETS[k].name : JP_LEGACY[k - JP_NPRESETS].name, pv);
        }
        engine = jp_new(44100.0f);       /* (the MPC's rate; made here, on the UI thread, never in process) */
        rate = 44100.0;
        for (int p = 0; p < JP_NPARAM; p++) sent[p] = -1.0f;
        setProgram(0);   /* a new instance: the INIT PATCH */
    }
    ~Yr1998Mpc() override { jp_free(engine); }

    void parameterChanged(int index, float plain) override
    {
        if (plain < 0.5f || busy || index != kInit) return;
        busy = true;                     /* INIT: the patch's parameters as Init Patch's */
        float v[JP_NPARAM];
        jp_preset_values(0, v);
        for (int p = 0; p < JP_NPARAM; p++)
            if (!keptOnProgram(p)) setAndTell(mpcIndex(p), v[p]);
        busy = false;
    }

    void prepare(double sampleRate, int) override
    {
        if (sampleRate != rate) {
            jp_set_rate(engine, (float)sampleRate);
            rate = sampleRate;
        }
        for (int p = 0; p < JP_NPARAM; p++) sent[p] = -1.0f;
    }

    void reset() override
    {
        jp_all_off(engine);
        nq = 0;                          /* (the queued MIDI dropped, the grid's stretch sounds out) */
        for (int p = 0; p < JP_NPARAM; p++) sent[p] = -1.0f;
    }

    void process(mpc::ProcessContext &ctx) override
    {
        const int n = ctx.numFrames;
        float *L = ctx.outputs[0], *R = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        for (int p = 0; p < JP_NPARAM; p++) {
            float v = get(mpcIndex(p));
            if (v != sent[p]) { jp_param(engine, p, v); sent[p] = v; }
        }
        if (getBool(kInit)) { busy = true; set(kInit, 0.0f); busy = false; notifyHostParameterChanged(kInit); }
        const auto &t = ctx.transport;
        jp_transport(engine, t.valid && t.tempoValid ? t.bpm : 0.0, t.valid && t.ppqValid ? t.ppqPos : 0.0,
                     t.valid && t.playing ? 1 : 0);
        /* the engine on a fixed grid of GRID frames, one grid behind (the MIDI of a stretch known before it is
         * rendered): the same sound at any block size the MPC uses, each event at the start of its stretch */
        for (int i = 0; i < ctx.numMidiEvents && nq < QMAX; i++) {
            const mpc::MidiEvent &e = ctx.midi[i];
            q[nq] = e;
            qt[nq++] = clock + (uint64_t)mpc::clamp(e.sampleOffset, 0, n);
        }
        for (int i = 0; i < n; i++) {
            if (pos == GRID) {
                const uint64_t end = clock + (uint64_t)i;          /* (the stretch just ended: [end - GRID, end)) */
                int k = 0;
                for (int j = 0; j < nq; j++) {
                    if (qt[j] < end) midi(q[j]);
                    else { q[k] = q[j]; qt[k++] = qt[j]; }
                }
                nq = k;
                jp_render(engine, bufL, bufR, GRID);
                pos = 0;
            }
            L[i] = bufL[pos];
            if (R != L) R[i] = bufR[pos];
            else L[i] = 0.5f * (bufL[pos] + bufR[pos]);
            pos++;
        }
        clock += (uint64_t)n;
    }

    bool formatValue(int index, float plain, std::string &out) override
    {
        if (index >= JP_NPARAM) return false;
        char t[48];
        jp_value_text(engineIndex(index), plain, t, (int)sizeof t);
        out = fit(t);
        return true;
    }

private:
    /* the instrument's own (not the patch's): a program leaves them as they are */
    static bool keptOnProgram(int p) { return p == P_VOLUME || p == P_TUNE || p == P_VOICES; }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "YR-1998";
        i.vendor = "swtdr34mz";
        i.uniqueId = MPC_FOURCC('Y', 'r', '9', '8');
        i.version = 1000;
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 44100 * 4;    /* (the delay's tail, about) */
        i.latencySamples = 32;        /* (the grid: see process) */
        return i;
    }

    void setAndTell(int i, float plain) { set(i, plain); notifyHostParameterChanged(i); }

    void midi(const mpc::MidiEvent &e)
    {
        if (e.isNoteOn()) jp_note_on(engine, e.note(), (float)e.velocity() / 127.0f);
        else if (e.isNoteOff()) jp_note_off(engine, e.note());
        else if (e.isPitchBend()) jp_bend(engine, (float)e.pitchBend() / 8192.0f);
        else if (e.isAftertouch()) jp_pressure(engine, (float)e.data[1] / 127.0f);
        else if (e.isController()) {
            int cc = e.controller(), v = e.controllerValue();
            if (cc == 1) jp_modwheel(engine, (float)v / 127.0f);
            else if (cc == 64) jp_sustain(engine, v >= 64);
            else if (cc == 74) jp_brightness(engine, (float)v / 127.0f);
            else if (cc == 120 || cc == 123) jp_all_off(engine);
            else if (cc == 121) { jp_bend(engine, 0); jp_modwheel(engine, 0); jp_sustain(engine, 0); jp_pressure(engine, 0); jp_brightness(engine, 0.5f); }
        }
    }

    jp_t *engine = nullptr;
    double rate = 0.0;
    float sent[JP_NPARAM];
    bool busy = false;
    static constexpr int GRID = 32, QMAX = 1024;
    float bufL[GRID] = {}, bufR[GRID] = {};
    int pos = GRID, nq = 0;
    uint64_t clock = 0, qt[QMAX] = {};
    mpc::MidiEvent q[QMAX];
};

} // namespace

MPC_PLUGIN_ENTRY(Yr1998Mpc)
