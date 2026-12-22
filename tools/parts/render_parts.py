#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 swtdr34mz (YR-1998)
"""YR-1998's parts as real objects: modelled here, lit by one window at the upper left, rendered with Blender's Cycles.
   pip install bpy numpy pillow;  python3 tools/parts/render_parts.py OUTDIR [knob dial cap key led screw slot ear bezel glass]
   Lengths are panel units. No two alike: each variant has its own wear, dust and tone. The pictures carry their own shadow
   in the alpha, faded out before the edge (no box round a part)."""
import bpy, math, sys, os
import numpy as np
from mathutils import Vector
from PIL import Image
OUT = sys.argv[1]; WHAT = sys.argv[2:] or ["knob", "dial", "cap", "key", "led", "screw", "slot", "ear", "bezel", "glass"]
SAMPLES = int(os.environ.get("SAMPLES", "110")); PPU = float(os.environ.get("PPU", "3"))
os.makedirs(OUT, exist_ok=True)
INK = (0.0075, 0.0075, 0.0082); BODY = (0.010, 0.044, 0.112)

def reset(seed=1, world=0.34, lamp=1.0):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.device = "CPU"; s.cycles.samples = SAMPLES; s.cycles.seed = seed
    s.cycles.use_denoising = True; s.cycles.denoiser = "OPENIMAGEDENOISE"; s.cycles.max_bounces = 7
    s.render.film_transparent = True; s.view_settings.view_transform = "Standard"
    s.render.image_settings.file_format = "PNG"; s.render.image_settings.color_mode = "RGBA"
    w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True
    b = w.node_tree.nodes["Background"]; b.inputs[0].default_value = (0.88, 0.94, 1.0, 1); b.inputs[1].default_value = world
    if lamp:
        area(s, (-250, 270, 420), 150, 3.4e6 * lamp, (1.0, 0.98, 0.95))
        area(s, (90, -420, 230), 420, 4.2e5 * lamp, (0.90, 0.95, 1.0), 60)
    return s

def area(s, loc, size, power, col=(1, 1, 1), sy=None):
    l = bpy.data.lights.new("a", "AREA"); l.energy = power; l.size = size; l.color = col
    if sy: l.shape = "RECTANGLE"; l.size_y = sy
    o = bpy.data.objects.new("a", l); s.collection.objects.link(o); o.location = loc
    o.rotation_euler = (Vector((0, 0, 0)) - Vector(loc)).to_track_quat("-Z", "Y").to_euler(); return o

def camera(s, w, h, ppu=None):
    ppu = ppu or PPU
    c = bpy.data.cameras.new("c"); c.type = "ORTHO"; c.clip_end = 5000; c.sensor_fit = "HORIZONTAL"; c.ortho_scale = w
    o = bpy.data.objects.new("c", c); s.collection.objects.link(o); s.camera = o; o.location = (0, 0, 900)
    s.render.resolution_x = round(w * ppu); s.render.resolution_y = round(h * ppu); s.render.resolution_percentage = 100

def mat(name, col, rough, metal=0.0, spec=0.5, bump=0.0, bscale=1.0, aniso=0.0, emit=None, power=0.0, rvar=0.0, dust=0.0, dustcol=(0.30, 0.28, 0.25), dseed=0.0, stretch=(1, 1, 1), coat=0.0):
    """dust: how much of the surface has some (in patches, not everywhere)"""
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; p = nt.nodes["Principled BSDF"]; L = nt.links.new
    p.inputs["Base Color"].default_value = (*col, 1); p.inputs["Roughness"].default_value = rough; p.inputs["Metallic"].default_value = metal
    p.inputs["Specular IOR Level"].default_value = spec; p.inputs["Anisotropic"].default_value = aniso; p.inputs["Coat Weight"].default_value = coat
    if emit: p.inputs["Emission Color"].default_value = (*emit, 1); p.inputs["Emission Strength"].default_value = power
    t = nt.nodes.new("ShaderNodeTexCoord"); mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = stretch
    mp.inputs["Location"].default_value = (dseed * 37.0, dseed * 11.0, dseed * 5.0); L(t.outputs["Object"], mp.inputs[0])
    def noise(sc, det=5):
        n = nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = sc; n.inputs["Detail"].default_value = det; L(mp.outputs[0], n.inputs["Vector"]); return n.outputs[0]
    def rng(v, a, b, c, d):
        r = nt.nodes.new("ShaderNodeMapRange"); r.inputs[1].default_value = a; r.inputs[2].default_value = b; r.inputs[3].default_value = c; r.inputs[4].default_value = d; L(v, r.inputs[0]); return r.outputs[0]
    if bump:
        b = nt.nodes.new("ShaderNodeBump"); b.inputs["Strength"].default_value = bump; b.inputs["Distance"].default_value = 0.25; L(noise(bscale), b.inputs["Height"]); L(b.outputs[0], p.inputs["Normal"])
    if rvar: L(rng(noise(0.07, 4), 0.32, 0.68, max(0.02, rough - rvar), rough + rvar), p.inputs["Roughness"])
    if dust:
        mul = nt.nodes.new("ShaderNodeMath"); mul.operation = "MULTIPLY"
        L(rng(noise(0.055, 2), 0.42, 0.68, 0.0, dust), mul.inputs[0]); L(rng(noise(1.4, 3), 0.50, 0.66, 0.05, 1.0), mul.inputs[1])
        mx = nt.nodes.new("ShaderNodeMix"); mx.data_type = "RGBA"; L(mul.outputs[0], mx.inputs[0]); mx.inputs[6].default_value = (*col, 1); mx.inputs[7].default_value = (*dustcol, 1); L(mx.outputs[2], p.inputs["Base Color"])
    return m

def turned(name, col, rough, seed):
    """a cap faced on the lathe: rings so fine that the light fans out over them; hands have dulled it in places"""
    m = mat(name, col, rough, 1.0, aniso=0.72, rvar=0.045, dseed=seed); nt = m.node_tree; p = nt.nodes["Principled BSDF"]; L = nt.links.new
    g = nt.nodes.new("ShaderNodeTangent"); g.direction_type = "RADIAL"; g.axis = "Z"; L(g.outputs[0], p.inputs["Tangent"])
    t = nt.nodes.new("ShaderNodeTexCoord"); w = nt.nodes.new("ShaderNodeTexWave"); w.wave_type = "RINGS"; w.rings_direction = "Z"; w.inputs["Scale"].default_value = 0.62; w.inputs["Distortion"].default_value = 0.8
    L(t.outputs["Object"], w.inputs["Vector"])
    n = nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = 0.9; n.inputs["Detail"].default_value = 8
    mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (0.10, 2.4, 1); mp.inputs["Rotation"].default_value = (0, 0, seed * 1.7); L(t.outputs["Object"], mp.inputs[0]); L(mp.outputs[0], n.inputs["Vector"])
    ad = nt.nodes.new("ShaderNodeMath"); ad.operation = "ADD"; L(w.outputs[1], ad.inputs[0]); L(n.outputs[0], ad.inputs[1])
    b = nt.nodes.new("ShaderNodeBump"); b.inputs["Strength"].default_value = 0.10; b.inputs["Distance"].default_value = 0.12; L(ad.outputs[0], b.inputs["Height"]); L(b.outputs[0], p.inputs["Normal"]); return m

def lathe(s, prof, mats, seg=360, mod=None, zmod=None, name="l"):
    """prof: [(r, z, material up to the next point, how deep the flutes are here)]"""
    v, f, mi = [], [], []
    for q in prof:
        for i in range(seg):
            a = 2 * math.pi * i / seg; r = q[0] * (1 - (q[3] if len(q) > 3 else 0) * (mod(a) if mod else 0)); x, y = r * math.cos(a), r * math.sin(a)
            v.append((x, y, q[1] + (zmod(x, y, q[0]) if zmod else 0)))
    for k in range(len(prof) - 1):
        for i in range(seg):
            j = (i + 1) % seg; f.append((k * seg + i, k * seg + j, (k + 1) * seg + j, (k + 1) * seg + i)); mi.append(prof[k][2])
    me = bpy.data.meshes.new(name); me.from_pydata(v, [], f)
    for m in mats: me.materials.append(m)
    for i, p in enumerate(me.polygons): p.material_index = mi[i]; p.use_smooth = True
    me.update(); o = bpy.data.objects.new(name, me); s.collection.objects.link(o); me.set_sharp_from_angle(angle=math.radians(32)); return o

def catcher(col=INK):
    bpy.ops.mesh.primitive_plane_add(size=1600); o = bpy.context.object; o.is_shadow_catcher = True; o.data.materials.append(mat("panel", col, 0.4)); return o

def render(s, name, fade=0.10):
    f = os.path.join(OUT, name + ".png"); s.render.filepath = f; bpy.ops.render.render(write_still=True)
    a = np.asarray(Image.open(f).convert("RGBA")).astype(np.float32); h, w = a.shape[:2]
    if fade:
        ex = np.clip(np.minimum(np.arange(w) + 0.5, w - 0.5 - np.arange(w)) / (fade * w), 0, 1); ey = np.clip(np.minimum(np.arange(h) + 0.5, h - 0.5 - np.arange(h)) / (fade * h), 0, 1)
        e = ex[None, :] * ey[:, None]; e = e * e * (3 - 2 * e); al = a[..., 3] / 255
        al = np.where(al < 0.97, np.clip((al - 0.02) / 0.98, 0, 1) * e, al); a[..., 3] = al * 255; a[al <= 0] = 0
    save(a, f)

def save(a, f): Image.fromarray(np.clip(a + 0.5, 0, 255).astype(np.uint8)).save(f, optimize=True)

# ------------------------------------------------------------------ knobs (R 40, 30 flutes: four pictures turn them)
FL = 30
def flutes(phase): return lambda a: (0.5 + 0.5 * math.cos(FL * (a - phase))) ** 1.6
def knobparts(v, R, phase, zmod=None):
    k = R / 40.0
    rub = mat("rubber", (0.0065, 0.0065, 0.0072), 0.46, 0, 0.45, bump=0.25, bscale=1.6, dust=(0.30, 0.14, 0.42, 0.22)[v], dseed=v + 1)
    ring = mat("ring", (0.004, 0.004, 0.0045), 0.22, 0, 0.6)
    tone = ((0.62, 0.625, 0.64), (0.55, 0.55, 0.56), (0.66, 0.655, 0.645), (0.585, 0.60, 0.62))[v]
    al = turned("al", tone, (0.33, 0.40, 0.30, 0.36)[v], v + 1); ch = mat("chamfer", (0.80, 0.80, 0.82), 0.16, 1.0)
    prof = [(40, 0.2, 0, .035), (39.6, 5, 0, .06), (38.6, 11, 0, .075), (36.6, 15.5, 0, .085), (34.4, 17.6, 0, .05), (32.4, 18.4, 0, .012), (30.6, 18.6, 1, 0), (29.2, 18.5, 1, 0), (28.7, 17.2, 1, 0), (27.9, 17.2, 2, 0), (27.8, 21.4, 2, 0), (27.0, 22.3, 2, 0)]
    prof += [(26.8 * (1 - i / 28.0) + 0.001, 22.4 - 0.25 * (1 - (1 - i / 28.0) ** 2), 2 if i == 0 else 3, 0) for i in range(29)]
    return [(q[0] * k, q[1] * k, q[2], q[3]) for q in prof], [rub, ring, ch, al], flutes(phase), zmod
if "knob" in WHAT:
    for v in range(4):
        for ph in (range(4) if not os.environ.get('Q') else (0,)):
            s = reset(3 + v); catcher(); prof, m, md, _ = knobparts(v, 40, -ph / 4.0 * 2 * math.pi / FL)     # (clockwise on the panel)
            lathe(s, prof, m, 720, md); camera(s, 144, 144); render(s, f"knob{v}_{ph}")
if "dial" in WHAT:
    for i in (range(12) if not os.environ.get('Q') else (1,)):
        s = reset(9); catcher(); a = math.pi / 2 - i * math.pi / 6; cx, cy = 15 * math.cos(a), 15 * math.sin(a)
        def dimple(x, y, r): d = math.hypot(x - cx, y - cy) / 8.0; return -2.6 * (1 - d * d) ** 1.0 if d < 1 and r < 27 else 0
        prof, m, md, _ = knobparts(1, 44, 0, None); lathe(s, prof, m, 720, md, dimple); camera(s, 158, 158, 2.4); render(s, f"dial{i}")

# ------------------------------------------------------------------ the faders' caps: 54 x 34, ribs, a dished middle, a painted line
def extrude(s, prof, w, m, bev, name):
    n = len(prof); v = [(-w / 2, y, z) for y, z in prof] + [(w / 2, y, z) for y, z in prof]
    f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n))[::-1], tuple(range(n, 2 * n))]
    me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); me.materials.append(m); me.update(); o = bpy.data.objects.new(name, me); s.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode="OBJECT")
    b = o.modifiers.new("b", "BEVEL"); b.width = bev; b.segments = 3; b.limit_method = "ANGLE"; b.angle_limit = math.radians(28)
    for p in me.polygons: p.use_smooth = True
    me.set_sharp_from_angle(angle=math.radians(40)); return o
CAPS = [  # tone, roughness, dust, the line's colour, how worn it is, turn (degrees)
    (0.0085, 0.34, 0.10, (0.80, 0.80, 0.77), 0.10, 0.0), (0.0110, 0.44, 0.34, (0.74, 0.71, 0.62), 0.42, 1.3), (0.0075, 0.24, 0.05, (0.82, 0.82, 0.80), 0.22, -0.7),
    (0.0170, 0.50, 0.22, (0.66, 0.62, 0.52), 0.55, 0.5), (0.0095, 0.38, 0.46, (0.78, 0.77, 0.73), 0.15, -1.5), (0.0125, 0.29, 0.14, (0.76, 0.74, 0.68), 0.34, 0.9)]
if "cap" in WHAT:
    for i, (tone, rough, dust, lc, worn, turn) in enumerate(CAPS):
        s = reset(20 + i); catcher()
        body = mat("cap", (tone, tone, tone * 1.06), rough, 0, 0.5, bump=0.10, bscale=1.8, rvar=0.12, dust=dust, dseed=i + 3)
        half = [(17, 0.6), (16.4, 9), (15.6, 15.0), (14.0, 16.0), (13.2, 14.6), (12.2, 14.6), (11.4, 15.6), (10.4, 15.6), (9.6, 14.1), (8.6, 14.1), (7.8, 14.9), (6.8, 14.8), (5.6, 13.1), (3.2, 12.3), (1.3, 12.1)]
        o = extrude(s, half + [(-y, z) for y, z in half[::-1]], 54, body, 0.45, "cap")
        line = mat("line", lc, 0.5, 0, 0.3, bump=0.2, bscale=1.2); nt = line.node_tree; p = nt.nodes["Principled BSDF"]
        t = nt.nodes.new("ShaderNodeTexCoord"); n = nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = 1.5; n.inputs["Detail"].default_value = 9
        mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Location"].default_value = (i * 9.1, i * 3.3, 0); mp.inputs["Scale"].default_value = (0.35, 1.6, 1); nt.links.new(t.outputs["Object"], mp.inputs[0]); nt.links.new(mp.outputs[0], n.inputs["Vector"])
        r = nt.nodes.new("ShaderNodeValToRGB"); r.color_ramp.elements[0].position = 0.24 + 0.22 * worn; r.color_ramp.elements[0].color = (lc[0] * 0.10, lc[1] * 0.10, lc[2] * 0.10, 1); r.color_ramp.elements[1].position = 0.44 + 0.30 * worn; r.color_ramp.elements[1].color = (*lc, 1)
        nt.links.new(n.outputs[0], r.inputs[0]); nt.links.new(r.outputs[0], p.inputs["Base Color"])
        q = extrude(s, [(1.35, 12.0), (1.25, 12.45), (-1.25, 12.45), (-1.35, 12.0)], 52.6, line, 0.05, "line")
        for z in (o, q): z.rotation_euler[2] = math.radians(turn)
        camera(s, 108, 92, 3.4); render(s, f"cap{i}")

# ------------------------------------------------------------------ keys: 54 x 30, soft satin plastic, dished a little, in a dark well
def key(name, v, down, seed):
    s = reset(seed); catcher()
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, -1)); o = bpy.context.object; o.scale = (58.5, 34.5, 2.7); bpy.ops.object.transform_apply(scale=True); b = o.modifiers.new("b", "BEVEL"); b.width = 4.5; b.segments = 6; b.affect = "EDGES"; b.limit_method = "WEIGHT"; bw = o.data.attributes.new("bevel_weight_edge", "FLOAT", "EDGE")
    for ed in o.data.edges: bw.data[ed.index].value = 1.0 if abs(o.data.vertices[ed.vertices[0]].co.z - o.data.vertices[ed.vertices[1]].co.z) > 0.5 else 0.0
    o.data.materials.append(mat("well", (0.0003, 0.0003, 0.0003), 0.8, 0, 0.05))
    m = mat("key", ((0.021, 0.022, 0.025), (0.018, 0.0185, 0.021), (0.025, 0.0255, 0.028))[v], (0.42, 0.36, 0.47)[v], 0, 0.5, bump=0.13, bscale=2.2, rvar=0.10, dust=(0.04, 0.11, 0.07)[v], dseed=seed)
    W, H, top = 53.0, 29.0, 5.2 if down else 9.0; nx, ny = 72, 40; vs, fs = [], []
    for j in range(ny + 1):
        for i in range(nx + 1):
            x, y = W * (i / nx - 0.5), H * (j / ny - 0.5); r = 4.0; e = 2.4                      # (rounded corners, a rolled edge)
            qx, qy = max(abs(x) - (W / 2 - r), 0), max(abs(y) - (H / 2 - r), 0); d = r - math.hypot(qx, qy); d = max(d if qx or qy else min(W / 2 - abs(x), H / 2 - abs(y), r), 0) if (qx or qy) else min(W / 2 - abs(x), H / 2 - abs(y))
            if qx and qy and math.hypot(qx, qy) > r: k = r / math.hypot(qx, qy); x = math.copysign(W / 2 - r + qx * k, x); y = math.copysign(H / 2 - r + qy * k, y); d = 0
            z = top - (e - e * math.sqrt(max(0, 1 - (1 - min(d / e, 1)) ** 2))) - 0.9 * (1 - (2 * x / W) ** 2) * (1 - (2 * y / H) ** 2)
            vs.append((x, y, z if d > 0 else top - 4.5))
    for j in range(ny):
        for i in range(nx): a = j * (nx + 1) + i; fs.append((a, a + 1, a + nx + 2, a + nx + 1))
    me = bpy.data.meshes.new("k"); me.from_pydata(vs, [], fs); me.materials.append(m)
    for p in me.polygons: p.use_smooth = True
    o = bpy.data.objects.new("k", me); s.collection.objects.link(o); o.rotation_euler[2] = math.radians((0.0, 0.6, -0.5)[v]); camera(s, 96, 72, 3.4); render(s, name)
if "key" in WHAT:
    for v in range(3): key(f"key{v}", v, False, 40 + v)
    key("keydn", 1, True, 41)

# ------------------------------------------------------------------ LEDs: a 3 mm lens in its hole
if "led" in WHAT:
    for on in (0, 1):
        s = reset(50); catcher(); lathe(s, [(7.2, 0.05, 0), (6.6, 0.35, 0), (5.7, 0.1, 0), (0.001, 0.05, 0)], [mat("hole", (0.002, 0.002, 0.002), 0.45)], 96)
        lens = mat("lens", (0.085, 0.006, 0.006) if not on else (0.8, 0.05, 0.03), 0.14, 0, 0.6, emit=(1.0, 0.045, 0.018) if on else None, power=0.75, coat=0.5)
        if on:
            nt = lens.node_tree; p = nt.nodes["Principled BSDF"]; t = nt.nodes.new("ShaderNodeTexCoord"); mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (1 / 5.6, 1 / 5.6, 0)
            g = nt.nodes.new("ShaderNodeTexGradient"); g.gradient_type = "SPHERICAL"; c = nt.nodes.new("ShaderNodeValToRGB"); c.color_ramp.elements[0].color = (0.42, 0.006, 0.004, 1); c.color_ramp.elements[1].color = (1.0, 0.72, 0.50, 1); e = c.color_ramp.elements.new(0.42); e.color = (1.0, 0.06, 0.025, 1)
            for a, b in ((t.outputs["Object"], mp.inputs[0]), (mp.outputs[0], g.inputs[0]), (g.outputs[0], c.inputs[0]), (c.outputs[0], p.inputs["Emission Color"])): nt.links.new(a, b)
        lathe(s, [(5.4, 0.1, 0), (5.4, 1.4, 0)] + [(5.4 * math.cos(a * math.pi / 32), 1.4 + 3.4 * math.sin(a * math.pi / 32), 0) for a in range(1, 16)] + [(0.001, 4.8, 0)], [lens], 96)
        camera(s, 24, 24, 8); render(s, f"led{on}")

# ------------------------------------------------------------------ rack screws, the faders' slots, the ears' slots
if "screw" in WHAT:
    for i, rot in enumerate((0.35, 1.1)):
        s = reset(60 + i); catcher(BODY)
        def cross(x, y, r):
            c, sn = math.cos(rot), math.sin(rot); u, w = abs(x * c + y * sn), abs(-x * sn + y * c); d = min(max(u - 7.2, w - 1.5), max(w - 7.2, u - 1.5)); return -3.4 * min(max(-d / 0.8 + 0.4, 0), 1) if r < 10 else 0
        lathe(s, [(16.6, 0.2, 1, 0), (16.6, 1.5, 1, 0), (16.0, 1.9, 1, 0), (13.6, 1.9, 0, 0), (13.5, 3.0, 0, 0), (13.0, 5.2, 0, 0)] + [(12.6 * (1 - k / 90.0) + 0.001, 5.6 + 2.0 * (1 - (1 - k / 90.0) ** 2), 0, 0) for k in range(91)], [mat("steel", (0.60, 0.60, 0.61), 0.27, 1.0, bump=0.10, bscale=0.8, rvar=0.1, dseed=i), mat("washer", (0.0025, 0.0025, 0.0028), 0.6, 0, 0.3)], 512, None, cross)
        camera(s, 62, 62, 4); render(s, f"screw{i}")
def slotted(s, w, h, depth, col, size=900, felt=False):
    flip = w > h; w, h = min(w, h), max(w, h); rr = w / 2; n = 48; ring = [(rr * math.cos(math.pi * i / n), h / 2 - rr + rr * math.sin(math.pi * i / n)) for i in range(n + 1)] + [(-rr * math.cos(math.pi * i / n), -h / 2 + rr - rr * math.sin(math.pi * i / n)) for i in range(n + 1)]
    if flip: ring = [(-y, x) for x, y in ring]
    N = len(ring); out = lambda x, y: tuple(c / max(abs(x), abs(y) * 0.6, 1e-3) * size for c in (x, y))
    me = bpy.data.meshes.new("p"); me.from_pydata([(x, y, 0) for x, y in ring] + [(*out(x, y), 0) for x, y in ring], [], [(k, N + k, N + (k + 1) % N, (k + 1) % N) for k in range(N)]); o = bpy.data.objects.new("p", me); s.collection.objects.link(o); me.materials.append(mat("panel", col, 0.4)); o.is_shadow_catcher = True
    off = lambda x, y, d: (x * (1 - d / max(math.hypot(x, y), 1e-3)) if h < 80 else math.copysign(max(abs(x) - d, 0), x), y * (1 - d / max(math.hypot(x, y), 1e-3)) if h < 80 else y)
    v = [(x, y, 0.03) for x, y in ring] + [(*off(x, y, 0.5), -0.4) for x, y in ring] + [(*off(x, y, 0.9), -1.2) for x, y in ring] + [(*off(x, y, 0.9), -depth) for x, y in ring]
    f = [(j * N + k, j * N + (k + 1) % N, (j + 1) * N + (k + 1) % N, (j + 1) * N + k) for j in range(3) for k in range(N)] + [tuple(range(3 * N, 4 * N))]
    me = bpy.data.meshes.new("h"); me.from_pydata(v, [], f); me.materials.append(mat("lip", (0.10, 0.10, 0.105) if felt else (0.35, 0.36, 0.38), 0.32, 0.6)); me.materials.append(mat("dark", (0.006, 0.006, 0.006), 0.9, bump=1.0, bscale=1.3, dust=0.10 if felt else 0.0))
    for i, q in enumerate(me.polygons): q.material_index = 0 if i < 2 * N else 1
    o = bpy.data.objects.new("h", me); s.collection.objects.link(o)
if "slot" in WHAT: s = reset(70); slotted(s, 11, 272, 16, INK, felt=True); camera(s, 34, 296); render(s, "slot", 0.02)
if "ear" in WHAT: s = reset(71); slotted(s, 50, 28, 26, BODY); camera(s, 80, 56); render(s, "ear", 0.06)

# ------------------------------------------------------------------ the display: a moulded bezel, and what its glass mirrors
DW, DH = 360.0, 130.0
def frame(s, m):
    o0 = [(DW / 2 + 15, DH / 2 + 15, 0.2), (DW / 2 + 14, DH / 2 + 14, 4.2), (DW / 2 + 12.5, DH / 2 + 12.5, 5.4), (DW / 2 + 5.5, DH / 2 + 5.5, 5.4), (DW / 2 + 4, DH / 2 + 4, 4.6), (DW / 2 + 0.6, DH / 2 + 0.6, -3.0)]
    rad = [11, 10.5, 9.5, 5.5, 4.5, 2.5]; ns = 10; vs, fs = [], []; N = 4 * (ns + 1)
    for (a, b, z), r in zip(o0, rad):
        for cx, cy, st in ((a - r, b - r, 0), (-a + r, b - r, 90), (-a + r, -b + r, 180), (a - r, -b + r, 270)):
            for i in range(ns + 1): t = math.radians(st + 90 * i / ns); vs.append((cx + r * math.cos(t), cy + r * math.sin(t), z))
    for j in range(len(o0) - 1):
        for k in range(N): fs.append((j * N + k, j * N + (k + 1) % N, (j + 1) * N + (k + 1) % N, (j + 1) * N + k))
    me = bpy.data.meshes.new("f"); me.from_pydata(vs, [], fs); me.materials.append(m); me.update()
    for p in me.polygons: p.use_smooth = True
    me.set_sharp_from_angle(angle=math.radians(35)); o = bpy.data.objects.new("f", me); s.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode="OBJECT")
def bezelmat(): return mat("bezel", (0.0095, 0.0095, 0.0105), 0.36, 0, 0.5, bump=0.22, bscale=1.5, rvar=0.08, dust=0.07, dseed=2)
if "bezel" in WHAT:
    s = reset(80); catcher(); frame(s, bezelmat()); camera(s, DW + 60, DH + 60); render(s, "bezel", 0.05)
if "glass" in WHAT:
    # black glass bowed a little: a window (its cross bar), the lamp's softbox and a pale wall lie in it, out of focus
    s = reset(81, 0.02, 0.0); frame(s, bezelmat())
    g = mat("glass", (0, 0, 0), 0.085, 0, 0.62); nt = g.node_tree; p = nt.nodes["Principled BSDF"]
    t = nt.nodes.new("ShaderNodeTexCoord"); n = nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = 0.028; n.inputs["Detail"].default_value = 7; nt.links.new(t.outputs["Object"], n.inputs["Vector"])
    r = nt.nodes.new("ShaderNodeMapRange"); r.inputs[1].default_value = 0.45; r.inputs[2].default_value = 0.75; r.inputs[3].default_value = 0.088; r.inputs[4].default_value = 0.112; nt.links.new(n.outputs[0], r.inputs[0]); nt.links.new(r.outputs[0], p.inputs["Roughness"])   # (wiped, not washed)
    nx, ny = 120, 48; vs = []; fs = []
    for j in range(ny + 1):
        for i in range(nx + 1): x, y = (DW + 2) * (i / nx - .5), (DH + 2) * (j / ny - .5); vs.append((x, y, 0.2 - x * x / 2600.0 / 2 - y * y / 1500.0 / 2))
    for j in range(ny):
        for i in range(nx): a = j * (nx + 1) + i; fs.append((a, a + 1, a + nx + 2, a + nx + 1))
    me = bpy.data.meshes.new("g"); me.from_pydata(vs, [], fs); me.materials.append(g)
    for q in me.polygons: q.use_smooth = True
    o = bpy.data.objects.new("g", me); s.collection.objects.link(o)
    def glow(x, y, w, h, power, col, z=1000, rot=0.0):
        bpy.ops.mesh.primitive_plane_add(size=1, location=(x, y, z), rotation=(0, 0, rot)); q = bpy.context.object; q.scale = (w, h, 1); q.data.materials.append(mat("e", (0, 0, 0), 1, 0, 0, emit=col, power=power)); q.visible_camera = False
    for ix in range(2):
        for iy in range(2): glow(60 + ix * 92 - iy * 22, 12 + iy * 84, 84, 76, 2.5, (0.84, 0.93, 1.0), rot=0.2)
    glow(-160, -175, 260, 60, 0.45, (1.0, 0.86, 0.66), rot=-0.1); glow(0, 420, 900, 320, 0.30, (0.8, 0.9, 1.0))
    camera(s, DW, DH, 2.6); render(s, "glass", 0)
    f = os.path.join(OUT, "glass.png"); a = np.asarray(Image.open(f).convert("RGB")).astype(np.float32); m = a.max(-1, keepdims=True); save(np.concatenate([np.where(m > 0, a / np.maximum(m, 1) * 255, 0), m], -1), f)   # (light only: its brightness is the alpha)
