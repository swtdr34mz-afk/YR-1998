#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 swtdr34mz (JP8888)
"""The factory patches, written the JP way (a knob 0..127, a bipolar one -64..+63, a choice by its name), made into
dsp/presets.c:   python3 tools/make_presets.py > dsp/presets.c
tools/levels.json (tools/calibrate.sh) sets each patch's AMP LEVEL so they all play about as loud."""
import json, os, subprocess, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def table():
    exe = os.path.join(tempfile.gettempdir(), "jp8888_params_dump")
    subprocess.run(["cc", "-O1", "-o", exe, os.path.join(ROOT, "tools/params_dump.c"), os.path.join(ROOT, "dsp/params.c"), "-lm"], check=True)
    return {p["id"]: p for p in json.loads(subprocess.run([exe], capture_output=True, text=True, check=True).stdout)}

T = table()
PRESETS = []

def norm(pid, v):
    p = T[pid]
    k = p["kind"]
    if k == 0: return max(0, min(127, int(v))) / 127.0
    if k == 1: return (max(-64, min(63, int(v))) + 64) / 127.0
    if k == 3: return 1.0 if v else 0.0
    if isinstance(v, str):
        if v not in p["choices"]: raise SystemExit(f"{pid}: no choice '{v}' in {p['choices']}")
        return float(p["choices"].index(v))
    return float(v)

def patch(name, cat, *parts, **kv):
    d = {}
    for part in parts: d.update(part)
    d.update(kv)
    for k in d:
        if k not in T: raise SystemExit(f"{name}: no parameter '{k}'")
    PRESETS.append((name, cat, d))

# ------------------------------------------------------------------------------------------- builders ---
def o1(wave="Super Saw", c1=57, c2=76): return {"o1_wave": wave, "o1_ctrl1": c1, "o1_ctrl2": c2}
def o2(wave="Saw", range=0, fine=0, c1=0, c2=0, sync=0):
    return {"o2_wave": wave, "o2_range": "0" if range == 0 else f"{range:+d}", "o2_fine": fine, "o2_ctrl1": c1, "o2_ctrl2": c2, "o2_sync": sync}
def mix(bal=-64, xmod=0, ring=0, shift=0, plfo=0, penv=0, pa=0, pd=45):
    return {"balance": bal, "xmod": xmod, "ring": ring, "osc_shift": "0 Oct" if shift == 0 else f"{shift:+d} Oct", "p_lfo1": plfo,
            "p_env": penv, "p_env_a": pa, "p_env_d": pd}
def flt(type="LPF", slope="-24dB", cut=127, res=0, key=0, lfo=0, env=0, a=0, d=64, s=127, r=45, vel=0):
    return {"f_type": type, "f_slope": slope, "f_cutoff": cut, "f_reso": res, "f_key": key, "f_lfo1": lfo, "f_env": env,
            "f_env_a": a, "f_env_d": d, "f_env_s": s, "f_env_r": r, "f_vel": vel}
def amp(level=100, lfo=0, a=0, d=64, s=127, r=38, vel=0):
    return {"a_level": level, "a_lfo1": lfo, "a_env_a": a, "a_env_d": d, "a_env_s": s, "a_env_r": r, "a_vel": vel}
def lfo1(wave="Tri", rate=70, fade=0, sync="Off"): return {"l1_wave": wave, "l1_rate": rate, "l1_fade": fade, "l1_sync": sync}
def lfo2(rate=76, pitch=0, filter=0, amp=0): return {"l2_rate": rate, "l2_pitch": pitch, "l2_filter": filter, "l2_amp": amp}
def mono(legato=1, porta=0, time=40): return {"mono": 1, "legato": legato, "porta": porta, "porta_time": time}
def uni(detune=40): return {"unison": 1, "uni_detune": detune}
def mfx(type, level): return {"mfx_type": type, "mfx_level": level}
def dly(level, time=64, fb=45, type="Panning L>R", sync="Off"): return {"dly_level": level, "dly_time": time, "dly_fb": fb, "dly_type": type, "dly_sync": sync}
def tone(bass=0, treble=0): return {"bass": bass, "treble": treble}
def arp(mode="Up", range="1 Oct", beat="1/16", hold=0): return {"arp_on": 1, "arp_mode": mode, "arp_range": range, "arp_beat": beat, "arp_hold": hold}

# ---------------------------------------------------------------------------------------------- INIT ---
patch("Init Patch", "INIT")

# ---------------------------------------------------------------------------------------------- LEAD ---
patch("Hyper Saw Lead", "LEAD", o1("Super Saw", 70, 92), flt(cut=100, res=12, env=18, d=60, s=96), amp(r=40),
      lfo1(rate=72, fade=50), mix(plfo=8), mfx("S.Chorus Slow", 40), dly(42, sync="1/8.", fb=42))
patch("Trance Lead 99", "LEAD", o1("Super Saw", 84, 112), o2("Saw", range=12), mix(bal=-40), flt(cut=112, env=10, d=50, s=110),
      amp(r=46), mfx("S.Chorus Mid", 32), dly(48, sync="1/8.", fb=50), tone(treble=8))
patch("Mono Sync Lead", "LEAD", o1("Saw", 62, 44), flt(cut=92, res=34, env=16, d=55, s=80), amp(r=30), lfo1(rate=48),
      mono(porta=1, time=28), dly(30, sync="1/8", fb=30))
patch("Feedback Scream", "LEAD", o1("Feedback Osc", 104, 26), flt(cut=86, res=40, env=12), amp(r=34), mono(porta=1, time=22),
      mfx("Distortion", 34), dly(34, sync="1/4", fb=38), lfo1(rate=74, fade=60), mix(plfo=10))
patch("Square Lead", "LEAD", o1("Square", 30, 40), o2("Square", range=-12), mix(bal=0), flt(cut=96, res=18, env=14, d=58, s=90),
      amp(r=34), lfo1(rate=50), dly(36, sync="1/8.", fb=40))
patch("Hoover 1998", "LEAD", o1("Super Saw", 112, 127), o2("Saw", range=-12, fine=8), mix(bal=-12, penv=-24, pa=0, pd=58),
      flt(cut=108, res=10), amp(r=40), mono(legato=0, porta=1, time=44), uni(70), mfx("S.Chorus Fast", 58), tone(bass=6))
patch("Tri Mod Whistle", "LEAD", o1("Tri Mod", 40, 62), flt(cut=127), amp(a=8, r=40), lfo1(rate=80, fade=70), mix(plfo=12),
      dly(40, sync="1/8.", fb=44, type="Panning R>L"))
patch("Unison Lead", "LEAD", o1("Saw", 0, 0), o2("Saw", fine=12), mix(bal=0), flt(cut=98, res=22, env=20, d=50, s=86), amp(r=36),
      mono(porta=1, time=30), uni(56), mfx("S.Chorus Clear", 40), dly(38, sync="1/8.", fb=40))

# ----------------------------------------------------------------------------------------------- PAD ---
patch("Super Saw Pad", "PAD", o1("Super Saw", 60, 100), flt(cut=76, res=6, env=16, a=70, d=90, s=92, r=80),
      amp(a=70, r=82), mfx("S.Chorus Slow", 72), dly(46, time=80, fb=52, type="Panning Long"), lfo2(rate=40, filter=6))
patch("Glass Pad", "PAD", o1("Tri Mod", 46, 40), o2("Triangle", range=12), mix(bal=-10), flt(cut=104, env=-8, a=50, d=90, s=90, r=85),
      amp(a=62, r=90), mfx("S.Chorus Clear", 80), dly(44, time=84, fb=55, type="Panning Long"))
patch("Dark Strings", "PAD", o1("Super Saw", 46, 82), flt(slope="-12dB", cut=70, env=10, a=50, d=80, s=100, r=75),
      amp(a=56, s=112, r=72), lfo2(rate=62, pitch=4), mfx("S.Chorus Mid", 70), tone(bass=8, treble=-6))
patch("Noise Choir", "PAD", o1("Noise", 92, 112), o2("Saw", range=12), mix(bal=-24), flt(cut=88, res=22, env=12, a=60, d=90, s=90, r=80),
      amp(a=68, r=86), mfx("S.Chorus Slow", 90), dly(40, time=86, fb=48, type="Panning Long"))
patch("Jet Pad", "PAD", o1("Super Saw", 66, 96), flt(cut=84, res=12, a=60, d=90, s=100, r=80), amp(a=60, r=82), mfx("Jet Phasing", 96),
      dly(30, time=90, fb=50, type="Mono Long"))
patch("Freeze Pad", "PAD", o1("Square", 40, 70), o2("Square", range=12, c1=30, c2=60), mix(bal=-16), lfo1(rate=40),
      flt(cut=90, env=10, a=60, d=90, s=96, r=80), amp(a=64, r=84), mfx("Freeze Phase 1", 82), dly(36, time=88, fb=48, type="Panning Long"))
patch("Twisting Pad", "PAD", o1("Saw"), o2("Saw", fine=12), mix(bal=0), flt(cut=80, res=20, a=40, env=12, d=90, s=90, r=80),
      amp(a=54, r=84), mfx("Twisting", 74), dly(34, time=84, fb=46, type="Panning Long"))
patch("Deep Phase Pad", "PAD", o1("Super Saw", 54, 90), flt(cut=72, res=10, env=14, a=80, d=100, s=96, r=90), amp(a=76, r=92),
      mfx("Deep Phasing", 90), dly(40, time=92, fb=56, type="Panning Long"))
patch("Flanger Sweep", "PAD", o1("Super Saw", 72, 110), flt(cut=96, res=8, a=40, d=90, s=100, r=80), amp(a=50, r=80),
      mfx("Flanger Deep", 92), dly(30, time=80, fb=40, type="Panning Long"))

# ---------------------------------------------------------------------------------------------- BASS ---
patch("Saw Bass", "BASS", o1("Saw"), o2("Square", range=-12), mix(bal=0), flt(cut=40, res=30, env=40, d=50, s=30, r=24),
      amp(d=70, s=100, r=20), mono())
patch("Super Bass", "BASS", o1("Super Saw", 40, 60), mix(shift=-1), flt(cut=55, res=16, env=30, d=40, s=20, r=24), amp(r=22), mono())
patch("Sub Square", "BASS", o1("Square", 0, 0), o2("Triangle", range=-12), mix(bal=10), flt(cut=50, res=8, env=20, d=40, s=50),
      amp(r=20), mono(porta=1, time=24))
patch("Acid 1998", "BASS", o1("Saw"), flt(cut=30, res=100, env=46, d=36, s=0, r=24, vel=60), amp(d=60, s=110, r=16),
      mono(porta=1, time=20), mfx("Distortion", 26), dly(26, sync="1/8.", fb=36))
patch("Feedback Bass", "BASS", o1("Feedback Osc", 62, 0), flt(cut=45, res=26, env=36, d=46, s=24), amp(r=20), mono())
patch("Xmod Growl", "BASS", o1("Saw"), o2("Square", range=-5), mix(bal=-20, xmod=62), flt(cut=60, res=40, lfo=20),
      lfo1(rate=58), amp(r=22), mono())
patch("Reese 1998", "BASS", o1("Saw"), o2("Saw", fine=16), mix(bal=0, shift=-1), flt(slope="-24dB", cut=52, res=20, env=10),
      amp(r=24), uni(30), mono(), mfx("S.Chorus Slow", 24))

# ---------------------------------------------------------------------------------------------- POLY ---
patch("Poly Stab", "POLY", o1("Super Saw", 60, 100), flt(cut=58, res=22, env=42, d=46, s=0, r=34), amp(d=64, s=0, r=34),
      mfx("S.Chorus Mid", 40), dly(40, sync="1/8.", fb=40))
patch("Chord Pluck", "POLY", o1("Saw"), o2("Square", fine=6), mix(bal=-6), flt(cut=46, res=14, env=46, d=40, s=0, r=40, vel=40),
      amp(d=52, s=0, r=40, vel=40), dly(44, sync="1/8", fb=44))
patch("Ring Bell", "POLY", o1("Triangle"), o2("Triangle", range=19), mix(bal=30, ring=1), flt(cut=110, env=-10, d=80, s=60),
      amp(d=86, s=0, r=80), mfx("S.Chorus Clear", 50), dly(36, time=82, fb=44, type="Panning Long"))
patch("E-Piano 80", "POLY", o1("Triangle", 22, 0), o2("Square", range=12, c1=40), mix(bal=-40), flt(cut=88, env=12, d=70, s=50),
      amp(d=82, s=24, r=50, vel=60), mfx("S.Chorus Slow", 60), tone(treble=6))
patch("Brass 1998", "POLY", o1("Saw"), o2("Saw", fine=8), mix(bal=0, plfo=4), flt(cut=60, env=34, a=30, d=60, s=80, r=40),
      amp(a=16, r=40), lfo1(rate=72, fade=64), mfx("S.Chorus Slow", 30))
patch("Club Organ", "POLY", o1("Square", 0, 0), o2("Square", range=12), mix(bal=-20), flt(cut=106), amp(r=12),
      mfx("S.Chorus Fast", 70), tone(bass=6))
patch("Sync Keys", "POLY", o1("Triangle"), o2("Saw", range=12, sync=1), mix(bal=30), flt(cut=78, res=18, env=30, d=60, s=40),
      amp(d=70, s=60, r=40), dly(34, sync="1/4", fb=36))
patch("Velvet Keys", "POLY", o1("Tri Mod", 30, 30), o2("Saw", range=-12), mix(bal=-30), flt(slope="-12dB", cut=70, env=20, d=70, s=40, vel=50),
      amp(d=76, s=50, r=46, vel=50), mfx("S.Chorus Mid", 50), dly(30, time=74, fb=40, type="Panning Short"))

# ----------------------------------------------------------------------------------------------- ARP ---
patch("Arp Trance", "ARP", o1("Super Saw", 50, 80), flt(cut=70, res=30, env=30, d=34, s=0, r=30), amp(d=44, s=0, r=30),
      arp("Up", "2 Oct", "1/16"), dly(40, sync="1/8.", fb=44), mfx("S.Chorus Mid", 30))
patch("Gate Pad", "ARP", o1("Super Saw", 64, 100), flt(cut=84, res=10), amp(r=20), arp("Up", "1 Oct", "Trance Gate"),
      mfx("S.Chorus Slow", 60), dly(34, sync="1/8", fb=40))
patch("Echo Seq", "ARP", o1("Square", 30, 0), flt(cut=72, res=30, env=24, d=40, s=20), amp(d=50, s=40, r=30),
      arp("Up&Down", "2 Oct", "Echo"), dly(40, sync="1/8.", fb=48, type="Panning R>L"))
patch("Random Blips", "ARP", o1("Tri Mod", 30, 50), flt(cut=96, env=10, d=30, s=0), amp(d=36, s=0, r=40), arp("Random", "3 Oct", "1/16"),
      dly(50, sync="1/8.", fb=54))
patch("Offbeat Bass", "ARP", o1("Saw"), o2("Square", range=-12), mix(bal=0), flt(cut=44, res=26, env=36, d=34, s=10, r=20),
      amp(d=50, s=60, r=18), mono(legato=0), arp("Up", "1 Oct", "Offbeat 8"))
patch("Seq A Pluck", "ARP", o1("Feedback Osc", 40, 40), flt(cut=56, res=34, env=40, d=34, s=0, r=30), amp(d=40, s=0, r=30),
      arp("As Played", "2 Oct", "Seq A"), dly(40, sync="1/8.", fb=40))
patch("Gallop Lead", "ARP", o1("Super Saw", 58, 90), flt(cut=80, res=20, env=20, d=40, s=40), amp(r=24), arp("Up", "1 Oct", "Gallop"),
      dly(36, sync="1/8.", fb=40))

# ------------------------------------------------------------------------------------------------ FX ---
patch("Laser Drop", "FX", o1("Super Saw", 80, 100), mix(penv=63, pd=72), flt(cut=110), amp(d=74, s=0, r=60), dly(44, sync="1/8.", fb=50))
patch("Noise Sweep", "FX", o1("Noise", 127, 40), flt(type="LPF", slope="-12dB", cut=46, res=84, lfo=50), lfo1(rate=24), amp(a=60, r=90),
      dly(46, time=96, fb=60, type="Panning Long"))
patch("Feedback Drone", "FX", o1("Feedback Osc", 122, 92), o2("Saw", range=-12), mix(bal=-20, xmod=24), lfo2(rate=30, filter=20),
      flt(cut=70, res=40), amp(a=50, r=90), mfx("Freeze Phase 2", 80), dly(46, time=100, fb=64, type="Panning Long"))
patch("Distorted Saw", "FX", o1("Super Saw", 66, 100), flt(cut=88, res=20), amp(r=30), mfx("Distortion", 70), dly(28, sync="1/8.", fb=36))
patch("Wobble", "FX", o1("Saw"), o2("Square", range=-12), mix(bal=0), lfo1(sync="1/8"), flt(cut=40, res=52, lfo=48), amp(r=20), mono())
patch("Sci-Fi Ring", "FX", o1("Square", 20, 0), o2("Triangle", range=7), mix(bal=40, ring=1, xmod=40, plfo=30), lfo1("S&H", rate=80),
      flt(cut=96, res=30), amp(r=50), dly(44, sync="1/16", fb=58, type="Panning R>L"))

# ---------------------------------------------------------------------------------------------- out ---
def main():
    levels = {}
    lp = os.path.join(ROOT, "tools/levels.json")
    if os.path.exists(lp) and not os.environ.get("JP_NOLEVELS"):
        levels = json.load(open(lp))
    out = []
    w = out.append
    w("/* SPDX-License-Identifier: MPL-2.0\n * Copyright (C) 2026 swtdr34mz (JP8888) */")
    w("/* Made by tools/make_presets.py - not to be edited by hand. */")
    w('#include "presets.h"')
    w("#include <string.h>\n")
    w("typedef struct { const char *id; float v; } kv_t;\n")
    for i, (name, cat, d) in enumerate(PRESETS):
        d = dict(d)
        if name in levels:
            d["a_level"] = int(round(max(20, min(127, d.get("a_level", 100) * 10 ** (levels[name] / 40.0)))))
        w(f"static const kv_t P{i}[] = {{")
        for k, v in d.items():
            w(f'    {{ "{k}", {norm(k, v):.6f}f }},')
        w("    { 0, 0 } };")
    # NOTE (10.12.2026): dsp/presets.c now ends with the factory (INIT PATCH + 3 SIGNATURE) and calls this bank
    # JP_LEGACY - after regenerating, rename JP_PRESETS/JP_NPRESETS/jp_preset_values to the LEGACY names and keep that end.
    w("\nconst jp_preset_t JP_PRESETS[] = {")
    for name, cat, d in PRESETS: w(f'    {{ "{name}", "{cat}" }},')
    w("};")
    w(f"const int JP_NPRESETS = {len(PRESETS)};")
    w("static const kv_t *const PV[] = { " + ", ".join(f"P{i}" for i in range(len(PRESETS))) + " };\n")
    w("void jp_preset_values(int i, float *v)")
    w("{")
    w("    static int idx[%d][128];" % len(PRESETS))
    w("    static int ready = 0;")
    w("    if (!ready) {")
    w("        for (int p = 0; p < JP_NPRESETS; p++)")
    w("            for (int k = 0; PV[p][k].id && k < 128; k++) idx[p][k] = jp_param_find(PV[p][k].id);")
    w("        ready = 1;")
    w("    }")
    w("    for (int k = 0; k < JP_NPARAM; k++) v[k] = jp_param_info(k)->def;")
    w("    if (i < 0 || i >= JP_NPRESETS) return;")
    w("    for (int k = 0; PV[i][k].id && k < 128; k++) if (idx[i][k] >= 0) v[idx[i][k]] = PV[i][k].v;")
    w("}")
    for name, cat, d in PRESETS:
        if len(d) >= 128: raise SystemExit(f"{name}: too many values")
        if len(name) > 16: raise SystemExit(f"{name}: a name has 16 characters at the most")
    print("\n".join(out))

main()
