/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (YR-1998) */
/* STUDIO VIEW: the same synth, made for a mouse. Behind smoked glass a hall at night: haze, a fan of laser light, the
 * grain of film. On the glass every parameter at once: each oscillator's wave as it is, the filter as a curve (drag its
 * point: sideways the cutoff, up and down the resonance; the band beside it: where the envelope takes it), the envelopes
 * as shapes to drag with faders of light under them, the LFOs as they swing, the arpeggio's steps, the signal and the
 * voices. Everything is drawn as vectors at the screen's own resolution. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "Theme.h"
#include "jp_law.h"
#include <cmath>

using namespace jp_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f, W = PanelView::W, H = PanelView::H;
const Colour TXT(0xffe9eef5), DIM(0xff8593a6), GLASS(0xc20a1019), GLASS2(0xd00c131d), EDGE(0xff24303f), WHITE(0xffffffff);
const Colour C_O1(0xffdbe6f5), C_O2(0xff8fb6ff), C_MIX(0xff5cc8ff), C_FLT(0xff45e0f5), C_ENV(0xffe9b44c), C_AMP(0xff7fa8ff),
    C_L1(0xffb794ff), C_L2(0xffe08cff), C_VOICE(0xff4df0c0), C_FX(0xffff7fa6), C_ARP(0xffff9a5a);

juce::Font mono(float h) { return juce::Font(juce::FontOptions(Fonts::get().mono).withHeight(h)).withExtraKerningFactor(0.03f); }
juce::Font cond(float h) { return Fonts::get().text(h).withExtraKerningFactor(0.07f); }

void glowStroke(juce::Graphics &g, const juce::Path &p, Colour c, float core, float spread = 1.0f)
{
    auto st = [](float w) { return juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour(c.withAlpha(0.05f)); g.strokePath(p, st(core * 7.0f * spread));
    g.setColour(c.withAlpha(0.12f)); g.strokePath(p, st(core * 3.4f * spread));
    g.setColour(c.withAlpha(0.96f)); g.strokePath(p, st(core));
    g.setColour(WHITE.withAlpha(0.35f)); g.strokePath(p, st(core * 0.35f));
}
void glowText(juce::Graphics &g, const juce::String &s, juce::Rectangle<float> r, juce::Justification j, Colour c, float glow = 1.0f)
{
    for (int k = 0; k < 3; k++) {
        const float o = 1.3f + (float)k * 1.6f;
        g.setColour(c.withAlpha(0.055f * glow));
        g.drawText(s, r.translated(o, 0), j); g.drawText(s, r.translated(-o, 0), j); g.drawText(s, r.translated(0, o), j); g.drawText(s, r.translated(0, -o), j);
    }
    g.setColour(c); g.drawText(s, r, j);
}
void screen(juce::Graphics &g, juce::Rectangle<float> r, Colour tint)
{
    juce::ColourGradient bg(Colour(0xff0a1522).interpolatedWith(tint, 0.06f), r.getCentreX(), r.getCentreY(), Colour(0xff03060b), r.getX(), r.getY(), true);
    g.setGradientFill(bg); g.fillRoundedRectangle(r, 8.0f);
    juce::ColourGradient in(Colour(0x70000000), 0, r.getY(), Colour(0x00000000), 0, r.getY() + 16.0f, false);
    g.setGradientFill(in); g.fillRoundedRectangle(r, 8.0f);
}
void screenGlass(juce::Graphics &g, juce::Rectangle<float> r)
{
    juce::ColourGradient sh(Colour(0x12ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.7f, false);
    g.setGradientFill(sh); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(Colour(0xff2b3a4c)); g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
}
void grid(juce::Graphics &g, juce::Rectangle<float> p, int nx, int ny, Colour c)
{
    g.setColour(c.withAlpha(0.07f));
    for (int k = 0; k <= nx; k++) { const float x = p.getX() + p.getWidth() * (float)k / (float)nx; g.drawLine(x, p.getY(), x, p.getBottom(), 0.8f); }
    for (int k = 0; k <= ny; k++) { const float y = p.getY() + p.getHeight() * (float)k / (float)ny; g.drawLine(p.getX(), y, p.getRight(), y, 0.8f); }
}
void handle(juce::Graphics &g, juce::Point<float> p, Colour c, bool act)
{
    const float r = act ? 11.0f : 8.5f;
    juce::ColourGradient gl(c.withAlpha(act ? 0.45f : 0.28f), p.x, p.y, c.withAlpha(0.0f), p.x + r * 2.6f, p.y, true);
    g.setGradientFill(gl); g.fillEllipse(p.x - r * 2.6f, p.y - r * 2.6f, r * 5.2f, r * 5.2f);
    g.setColour(Colour(0xff060a10)); g.fillEllipse(p.x - r, p.y - r, r * 2, r * 2);
    g.setColour(c); g.drawEllipse(p.x - r, p.y - r, r * 2, r * 2, 2.0f); g.fillEllipse(p.x - 2.6f, p.y - 2.6f, 5.2f, 5.2f);
}
void dashed(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, Colour c)
{
    const float d[2] = { 5.0f, 5.0f };
    g.setColour(c); g.drawDashedLine({ a, b }, d, 2, 1.0f);
}

/* a wave as the oscillators make it (t 0..1), for the little screens; c: CONTROL 1 */
float triOf(float t) { t -= std::floor(t); return t < 0.25f ? 4 * t : t < 0.75f ? 2 - 4 * t : 4 * t - 4; }
float shapeSquare(float t, float c) { t -= std::floor(t); return t < juce::jmin(0.95f, 0.5f + 0.472f * c) ? 0.85f : -0.85f; }
float shapeSaw(float t, float c)
{
    t -= std::floor(t);
    const float b = 1.2118f - 4.70f * juce::jmax(c, 0.0334f);
    return 0.62f * (2 * t - 1 - 13.1595f * b * t * (t - 0.5f) * (t - 1));
}
float shapeTri(float t, float c)
{
    float x = triOf(t) * (1.0f + 4.0f * c);
    return 0.88f * triOf(x * 0.25f);           /* (folded back at the edges) */
}
float shapeNoise(int k, float c)
{
    auto rnd = [](int i) { juce::uint32 h = (juce::uint32)i * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (float)(h & 0xffff) / 32768.0f - 1.0f; };
    const int smooth = 1 + (int)((1.0f - c) * 22.0f);
    float s = 0; for (int i = 0; i < smooth; i++) s += rnd(k + i);
    return juce::jlimit(-1.0f, 1.0f, s / std::sqrt((float)smooth) * 0.9f);
}
float osc1Shape(int w, float t, int k, float c, float c2)
{
    switch (w) {
    case W1_SUPERSAW: {
        static const float off[7] = { -0.110f, -0.063f, -0.0195f, 0, 0.0199f, 0.0622f, 0.1075f }, ph[7] = { 0.13f, 0.71f, 0.42f, 0, 0.87f, 0.29f, 0.58f };
        float s = 0;
        for (int i = 0; i < 7; i++) { float x = t * (1 + off[i] * c * c * 2.0f) + ph[i] * (i == 3 ? 0.0f : 0.25f + 0.75f * c); x -= std::floor(x); s += (2 * x - 1) * (i == 3 ? 1.0f - 0.55f * c2 : 0.62f * c2); }
        return juce::jlimit(-1.0f, 1.0f, s * 0.5f);
    }
    case W1_TRIMOD: { float y = juce::jlimit(1.375f, 2.02f, 1.635f - 0.967f * (c - 0.5f)) * triOf(t); if (y > 1) y -= 2; else if (y < -1) y += 2; return 0.85f * y; }
    case W1_NOISE: return 0.85f * shapeNoise(k, c);
    case W1_FEEDBACK: { float x = t - std::floor(t); float s = 2 * x - 1; for (int i = 1; i < 6; i++) { float q = x * (float)(i + 1) * (1.0f + c); q -= std::floor(q); s += (2 * q - 1) * std::pow(0.25f + 0.6f * c2, (float)i); } return juce::jlimit(-0.95f, 0.95f, s * 0.6f); }
    case W1_SQUARE: return shapeSquare(t, c);
    case W1_SAW: return shapeSaw(t, c);
    default: return shapeTri(t, c);
    }
}

class GlassButton : public juce::Component
{
public:
    GlassButton(juce::String t, std::function<void()> f, Colour c, std::function<bool()> l) : text(std::move(t)), onClick(std::move(f)), lit(std::move(l)), colour(c) {}
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        const bool on = lit && lit();
        g.setColour(GLASS2); g.fillRoundedRectangle(r, 8.0f);
        if (hover || down || on) { g.setColour(colour.withAlpha(down || on ? 0.2f : 0.09f)); g.fillRoundedRectangle(r, 8.0f); }
        g.setColour(hover || on ? colour.withAlpha(0.75f) : EDGE.brighter(0.3f)); g.drawRoundedRectangle(r, 8.0f, 1.3f);
        g.setFont(cond(29.0f));
        if (hover || on) glowText(g, text, r, juce::Justification::centred, TXT, 0.8f);
        else { g.setColour(TXT.withAlpha(0.88f)); g.drawText(text, r, juce::Justification::centred); }
    }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent &e) override { if (e.mods.isPopupMenu()) return; down = true; repaint(); if (onClick) onClick(); }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    juce::String text;
    std::function<void()> onClick;
    std::function<bool()> lit;
    Colour colour;
    bool hover = false, down = false;
};

/* the signal, steadied on a rising zero crossing, and a lamp for each voice */
class Scope : public juce::Component
{
public:
    explicit Scope(JpProcessor &p) : proc(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto r = b.withTrimmedBottom(36.0f);
        screen(g, r, C_FLT);
        grid(g, r.reduced(1.0f), 8, 4, C_FLT);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(r.toNearestInt());
            const int N = 700, S = JpProcessor::SCOPE;
            int start = (proc.scopeAt.load(std::memory_order_acquire) - N - 1000 + 2 * S) % S;
            for (int k = 0; k < 1000; k++) { const int i0 = (start + k) % S, i1 = (start + k + 1) % S; if (proc.scope[i0] <= 0.0f && proc.scope[i1] > 0.0f) { start = i1; break; } }
            float peak = 0.0f;
            for (int k = 0; k < N; k++) peak = std::max(peak, std::abs(proc.scope[(start + k) % S]));
            const float gain = 0.40f / std::max(0.12f, peak);
            juce::Path p;
            for (int k = 0; k < N; k += 2) {
                const float x = r.getX() + r.getWidth() * (float)k / (float)(N - 2), y = r.getCentreY() - proc.scope[(start + k) % S] * gain * r.getHeight();
                if (!k) p.startNewSubPath(x, y); else p.lineTo(x, y);
            }
            glowStroke(g, p, C_FLT, 2.4f);
        }
        screenGlass(g, r);
        const int max = JP_MAXVOICE, on = proc.voices.load();
        const float gap = 6.0f, w = (b.getWidth() - gap * (float)(max - 1)) / (float)max;
        for (int v = 0; v < max; v++) {
            juce::Rectangle<float> c(b.getX() + (float)v * (w + gap), b.getBottom() - 22.0f, w, 14.0f);
            if (v < on) { g.setColour(C_VOICE.withAlpha(0.16f)); g.fillRoundedRectangle(c.expanded(3.0f), 6.0f); }
            g.setColour(v < on ? C_VOICE : Colour(0xff121b27)); g.fillRoundedRectangle(c, 3.0f);
            g.setColour(v < on ? WHITE.withAlpha(0.4f) : EDGE); g.drawRoundedRectangle(c.reduced(0.5f), 3.0f, 1.0f);
        }
    }
private:
    JpProcessor &proc;
};
/* an LFO's lamp: it beats with it */
class LfoLamp : public juce::Component
{
public:
    LfoLamp(JpProcessor &p, int w, Colour c) : proc(p), which(w), colour(c) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        const float v = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * proc.lfoShown[which].load());
        auto c = getLocalBounds().toFloat().getCentre();
        juce::ColourGradient gl(colour.withAlpha(0.55f * v), c.x, c.y, colour.withAlpha(0.0f), c.x + 18.0f, c.y, true);
        g.setGradientFill(gl); g.fillEllipse(c.x - 18, c.y - 18, 36, 36);
        g.setColour(colour.withAlpha(0.22f + 0.78f * v)); g.fillEllipse(c.x - 6.5f, c.y - 6.5f, 13, 13);
        g.setColour(WHITE.withAlpha(0.6f * v)); g.fillEllipse(c.x - 3, c.y - 4, 5, 4);
    }
private:
    JpProcessor &proc;
    int which;
    Colour colour;
};

juce::Image makeBackdrop(float s)
{
    /* (written into pixel by pixel below: kept in memory, not on the graphics card) */
    juce::Image img(juce::Image::RGB, (int)std::lround(W * s), (int)std::lround(H * s), false, juce::SoftwareImageType());
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(s));
        juce::ColourGradient sky(Colour(0xff050b18), 0, 0, Colour(0xff0a1a30), 0, H, false);
        sky.addColour(0.6, Colour(0xff081426)); g.setGradientFill(sky); g.fillAll();
        auto haze = [&](float x, float y, float rx, float ry, Colour c) {
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::scale(1.0f, ry / rx, x, y));
            juce::ColourGradient h(c, x, y, c.withAlpha(0.0f), x + rx, y, true); h.addColour(0.45, c.withMultipliedAlpha(0.38f));
            g.setGradientFill(h); g.fillEllipse(x - rx, y - rx, rx * 2, rx * 2);
        };
        haze(1360, 1640, 1900, 620, Colour(0x663a7be0)); haze(1360, 1620, 900, 330, Colour(0x70e9a94c)); haze(300, 60, 1100, 640, Colour(0x3a2f8dff)); haze(2480, 120, 1100, 700, Colour(0x3017c4e8));
        /* the lasers: thin fans of light through the haze, from two heads high at the sides */
        auto fan = [&](float x, float y, float a0, float a1, int n, Colour c) {
            for (int k = 0; k < n; k++) {
                const float a = a0 + (a1 - a0) * (float)k / (float)(n - 1), len = 3200.0f, ex = x + std::cos(a) * len, ey = y + std::sin(a) * len, nx = -std::sin(a), ny = std::cos(a);
                for (auto &[wd, al] : { std::pair<float, float>{ 60.0f, 0.05f }, { 20.0f, 0.075f }, { 5.0f, 0.20f } }) {
                    juce::Path p; p.startNewSubPath(x, y); p.lineTo(ex + nx * wd, ey + ny * wd); p.lineTo(ex - nx * wd, ey - ny * wd); p.closeSubPath();
                    g.setGradientFill(juce::ColourGradient(c.withAlpha(al), x, y, c.withAlpha(0.0f), x + std::cos(a) * 2500.0f, y + std::sin(a) * 2500.0f, true)); g.fillPath(p);
                }
            }
            haze(x, y, 190, 190, c.withAlpha(0.35f));
        };
        fan(120, -30, 0.16f, 1.30f, 11, Colour(0xff45e0f5)); fan(W - 120, -30, PI - 1.30f, PI - 0.16f, 11, Colour(0xff5b8cff));
        g.setGradientFill(juce::ColourGradient(Colour(0x00000000), W * 0.5f, H * 0.5f, Colour(0x90000206), 0, 0, true)); g.fillAll();
    }
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
    juce::Random gr(77);
    for (int y = 0; y < bd.height; y++)
        for (int x = 0; x < bd.width; x++) {
            auto *p = bd.getPixelPointer(x, y); const int n = gr.nextInt(7) - 3;       /* (also keeps the wide fades from banding) */
            for (int k = 0; k < 3; k++) p[k] = (juce::uint8)juce::jlimit(0, 255, p[k] + n);
        }
    return img;
}
bool bipolar(int i) { return i >= 0 && jp_param_info(i)->kind == PK_BI; }
bool stepped(int i) { auto k = jp_param_info(i)->kind; return k == PK_CHOICE || k == PK_SWITCH; }
juce::String valueOf(Shell &s, int p) { return jpValueText(p, s.proc.value(p)); }
} // namespace

/* ------------------------------------------------------------------------------------ knob --- */
SKnob::SKnob(Shell &s, std::function<int()> t, juce::String l, Colour c, float d) : Control(s, std::move(t), std::move(l)), colour(c), diameter(d) {}
bool SKnob::hitTest(int x, int y)
{
    const juce::Point<float> c((float)getWidth() * 0.5f, diameter * 0.5f + 16.0f);
    return c.getDistanceFrom({ (float)x, (float)y }) <= diameter * 0.5f + 8.0f;
}
void SKnob::paint(juce::Graphics &g)
{
    const float R = diameter * 0.5f, cx = (float)getWidth() * 0.5f, cy = R + 16.0f, a0 = -0.75f * PI, a1 = 0.75f * PI;
    const bool bip = bipolar(index()), big = diameter > 80.0f;
    const float f = norm(), av = a0 + (a1 - a0) * f, from = bip ? 0.0f : a0;
    const int nt = big ? 41 : 31;
    for (int k = 0; k < nt; k++) {
        const float t = (float)k / (float)(nt - 1), a = a0 + (a1 - a0) * t;
        const bool major = k % ((nt - 1) / 2) == 0, on = bip ? (a >= std::min(from, av) - 0.01f && a <= std::max(from, av) + 0.01f) : t <= f + 0.001f;
        const float r0 = R + 6.0f, r1 = R + (major ? 13.0f : 10.0f);
        g.setColour(on ? colour.withAlpha(major ? 0.95f : 0.65f) : Colour(0xff45546a).withAlpha(major ? 0.95f : 0.55f));
        g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, major ? 1.8f : 1.1f);
    }
    juce::Path tr; tr.addCentredArc(cx, cy, R, R, 0, a0, a1, true);
    g.setColour(Colour(0xff162130)); g.strokePath(tr, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs(av - from) > 0.01f) { juce::Path va; va.addCentredArc(cx, cy, R, R, 0, std::min(from, av), std::max(from, av), true); glowStroke(g, va, colour, big ? 3.8f : 3.0f, 0.8f); }
    /* the body: a machined ring round dark glass */
    const float br = R - (big ? 13.0f : 10.5f);
    juce::ColourGradient sh(Colour(0xa0000000), cx, cy + 4.0f, Colour(0x00000000), cx + br + 9.0f, cy + 4.0f, true); sh.addColour(0.82, Colour(0x80000000));
    g.setGradientFill(sh); g.fillEllipse(cx - br - 9, cy + 4 - br - 9, br * 2 + 18, br * 2 + 18);
    juce::ColourGradient ring(Colour(0xff6d7b8c), cx, cy - br, Colour(0xff141a22), cx, cy + br, false); ring.addColour(0.5, Colour(0xff303a47));
    g.setGradientFill(ring); g.fillEllipse(cx - br, cy - br, br * 2, br * 2);
    const float cr = br * 0.84f;
    juce::ColourGradient cap(Colour(0xff26313f), cx - cr * 0.3f, cy - cr, Colour(0xff080c12), cx + cr * 0.2f, cy + cr, false);
    g.setGradientFill(cap); g.fillEllipse(cx - cr, cy - cr, cr * 2, cr * 2);
    g.setColour(Colour(0x60000000)); g.drawEllipse(cx - cr, cy - cr, cr * 2, cr * 2, 1.2f);
    juce::ColourGradient sp(Colour(0x26ffffff), cx, cy - cr, Colour(0x00ffffff), cx, cy + cr * 0.1f, false);
    g.setGradientFill(sp); g.fillEllipse(cx - cr * 0.78f, cy - cr * 0.94f, cr * 1.56f, cr * 1.0f);
    const float sx = std::sin(av), sy = -std::cos(av), px = cx + sx * cr * 0.80f, py = cy + sy * cr * 0.80f;
    g.setColour(TXT.withAlpha(0.92f)); g.drawLine(cx + sx * cr * 0.34f, cy + sy * cr * 0.34f, px, py, big ? 3.0f : 2.4f);
    g.setColour(colour.withAlpha(0.35f)); g.fillEllipse(px - 5, py - 5, 10, 10); g.setColour(colour); g.fillEllipse(px - 2.4f, py - 2.4f, 4.8f, 4.8f);
    const float w = (float)getWidth(), ty = cy + R + 9.0f;
    g.setFont(cond(big ? 26.0f : 23.5f)); g.setColour(TXT.withAlpha(0.95f));
    g.drawFittedText((shownName ? shownName() : label).toUpperCase(), juce::Rectangle<float>(0, ty, w, 26).toNearestInt(), juce::Justification::centred, 1, 0.75f);
    g.setFont(mono(big ? 20.0f : 18.5f)); g.setColour(colour.interpolatedWith(DIM, 0.25f));
    g.drawFittedText(jpValueText(index(), value()), juce::Rectangle<float>(0, ty + 24, w, 22).toNearestInt(), juce::Justification::centred, 1, 0.75f);
}
void SKnob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = norm(); begin(); }
void SKnob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick) return;
    setNorm(startV + (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (e.mods.isShiftDown() ? 1400.0f : 300.0f));
}
void SKnob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
static void wheelMove(Control &c, const juce::MouseWheelDetails &w, Shell &shell)
{
    if (w.deltaY == 0.0f) return;
    const int i = c.index(); const float step = stepped(i) ? 1.0f : 1.0f / 127.0f, v = shell.proc.value(i), n = juce::jlimit(0.0f, jp_param_max(i), v + step * (float)swtd::wheelSteps(&c, w));
    if (n == v) return;
    swtd::gestureTouch(&c, shell.proc.param(i));
    c.setValue(n);
}
void SKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { wheelMove(*this, w, shell); }

/* ----------------------------------------------------------------------------------- fader --- */
juce::Rectangle<float> SFader::track() const { return { (float)getWidth() * 0.5f - 4.0f, 18.0f, 8.0f, (float)getHeight() - 36.0f - 50.0f }; }
void SFader::paint(juce::Graphics &g)
{
    auto t = track();
    const bool bip = bipolar(index());
    const float f = norm(), y = t.getBottom() - f * t.getHeight(), y0 = bip ? t.getCentreY() : t.getBottom(), cx = t.getCentreX();
    for (int k = 0; k <= 10; k++) {
        const float yy = t.getY() + t.getHeight() * (float)k / 10.0f; const bool major = k % 5 == 0, on = (yy >= y - 0.5f && yy <= y0 + 0.5f) || (bip && yy >= y0 - 0.5f && yy <= y + 0.5f);
        g.setColour(on ? colour.withAlpha(0.75f) : Colour(0xff45546a).withAlpha(major ? 0.9f : 0.5f));
        for (float sd : { -1.0f, 1.0f }) g.drawLine(cx + sd * 13.0f, yy, cx + sd * (major ? 23.0f : 19.0f), yy, major ? 1.8f : 1.1f);
    }
    g.setColour(Colour(0xff04070c)); g.fillRoundedRectangle(t, 4.0f); g.setColour(EDGE.brighter(0.2f)); g.drawRoundedRectangle(t, 4.0f, 1.0f);
    if (std::abs(y - y0) > 1.0f) { juce::Path p; p.startNewSubPath(cx, y0); p.lineTo(cx, y); glowStroke(g, p, colour, 4.0f, 0.75f); }
    /* the cap: dark glass, a line of light across it */
    juce::Rectangle<float> c(cx - 22.0f, y - 14.0f, 44.0f, 28.0f);
    g.setColour(Colour(0x70000000)); g.fillRoundedRectangle(c.translated(0, 3.0f).expanded(1.5f), 7.0f);
    juce::ColourGradient b(Colour(0xff5a6878), 0, c.getY(), Colour(0xff10161e), 0, c.getBottom(), false); b.addColour(0.12, Colour(0xff2e3947)); b.addColour(0.5, Colour(0xff1a222d));
    g.setGradientFill(b); g.fillRoundedRectangle(c, 6.0f);
    g.setColour(Colour(0x50ffffff)); g.drawLine(c.getX() + 6, c.getY() + 1.0f, c.getRight() - 6, c.getY() + 1.0f, 1.0f);
    g.setColour(Colour(0xc0000000)); g.drawRoundedRectangle(c, 6.0f, 1.0f);
    juce::Path l; l.startNewSubPath(c.getX() + 8, y); l.lineTo(c.getRight() - 8, y); glowStroke(g, l, colour, 2.4f, 0.8f);
    const float w = (float)getWidth(), ty = t.getBottom() + 20.0f;
    g.setFont(cond(23.5f)); g.setColour(TXT.withAlpha(0.95f)); g.drawFittedText(label.toUpperCase(), juce::Rectangle<float>(0, ty, w, 26).toNearestInt(), juce::Justification::centred, 1, 0.75f);
    g.setFont(mono(18.5f)); g.setColour(colour.interpolatedWith(DIM, 0.25f)); g.drawFittedText(jpValueText(index(), value()), juce::Rectangle<float>(0, ty + 24, w, 22).toNearestInt(), juce::Justification::centred, 1, 0.75f);
}
void SFader::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    begin();
    auto t = track();
    const float y = t.getBottom() - norm() * t.getHeight();
    if (std::abs(e.position.y - y) > 18.0f && e.position.y < t.getBottom() + 12.0f && e.getNumberOfClicks() == 1) setNorm((t.getBottom() - e.position.y) / t.getHeight());   /* (beside the cap: it comes to the mouse) */
    startV = norm();
}
void SFader::mouseDrag(const juce::MouseEvent &e) { if (!menuClick) setNorm(startV - (float)e.getDistanceFromDragStartY() / (track().getHeight() * (e.mods.isShiftDown() ? 5.0f : 1.0f))); }
void SFader::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void SFader::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { wheelMove(*this, w, shell); }

/* --------------------------------------------------------------------------- choice, select --- */
void SChoice::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat().reduced(1.5f);
    const int n = names.size(), cur = (int)std::lround(value());
    g.setColour(GLASS2); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(EDGE.brighter(0.25f)); g.drawRoundedRectangle(r, 8.0f, 1.2f);
    for (int k = 0; k < n; k++) {
        auto c = r.withWidth(r.getWidth() / (float)n).withX(r.getX() + r.getWidth() * (float)k / (float)n);
        const bool on = n == 1 ? cur > 0 : k == cur;
        if (k > 0) { g.setColour(EDGE); g.drawLine(c.getX(), c.getY() + 10, c.getX(), c.getBottom() - 10, 1.0f); }
        auto in = c.reduced(4.0f);
        if (on) {
            g.setGradientFill(juce::ColourGradient(colour.withAlpha(0.07f), 0, in.getY(), colour.withAlpha(0.30f), 0, in.getBottom(), false)); g.fillRoundedRectangle(in, 6.0f);
            juce::Path bar; bar.startNewSubPath(in.getX() + 12, in.getBottom() - 3.0f); bar.lineTo(in.getRight() - 12, in.getBottom() - 3.0f); glowStroke(g, bar, colour, 2.4f, 0.7f);
        }
        const auto nm = names[k]; const Colour tc = on ? TXT : DIM;
        if (nm.startsWith("~")) {
            auto w = in.withSizeKeepingCentre(juce::jmin(38.0f, in.getWidth() - 14), 19.0f).translated(0, -2);
            juce::Path p; const float x0 = w.getX(), x1 = w.getRight(), y0 = w.getY(), y1 = w.getBottom(), xm = w.getCentreX(), ym = w.getCentreY();
            if (nm == "~saw") { p.startNewSubPath(x0, y1); p.lineTo(x1, y0); p.lineTo(x1, y1); }
            else if (nm == "~tri") { p.startNewSubPath(x0, ym); p.lineTo(x0 + (x1 - x0) * 0.25f, y0); p.lineTo(x0 + (x1 - x0) * 0.75f, y1); p.lineTo(x1, ym); }
            else { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(xm, y0); p.lineTo(xm, y1); p.lineTo(x1, y1); p.lineTo(x1, y0); }
            if (on) glowStroke(g, p, colour, 2.4f, 0.6f); else { g.setColour(tc); g.strokePath(p, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        } else {
            g.setFont(cond(n > 6 ? 23.0f : 25.0f));
            if (on) glowText(g, nm, in.translated(0, -1), juce::Justification::centred, tc, 0.6f); else { g.setColour(tc); g.drawText(nm, in.translated(0, -1), juce::Justification::centred); }
        }
    }
}
void SChoice::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    const int n = names.size();
    const float v = n == 1 ? (value() > 0.5f ? 0.0f : 1.0f) : (float)juce::jlimit(0, n - 1, (int)(e.position.x / (float)getWidth() * (float)n));
    if (v == value()) return;
    begin(); setValue(v); end();
    repaint();
}
void SSelect::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat().reduced(1.5f);
    screen(g, r, colour);
    g.setFont(cond(26.0f));
    glowText(g, jpValueText(index(), value()).toUpperCase(), r.withTrimmedLeft(16).withTrimmedRight(34), juce::Justification::centredLeft, value() > 0.5f || jp_param_info(index())->choice[0][0] != 'O' ? colour.interpolatedWith(WHITE, 0.35f) : DIM, 0.8f);
    juce::Path p; const float x = r.getRight() - 20, y = r.getCentreY(); p.startNewSubPath(x - 7, y - 3); p.lineTo(x, y + 4); p.lineTo(x + 7, y - 3);
    g.setColour(colour.withAlpha(0.8f)); g.strokePath(p, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    screenGlass(g, r);
}
void SSelect::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    juce::PopupMenu m; const int p = index(), cur = (int)std::lround(value());
    for (int i = 0; i < jp_param_info(p)->count; i++) m.addItem(i + 1, jpValueText(p, (float)i), true, i == cur);
    juce::Component::SafePointer<SSelect> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self](int r) { if (r <= 0 || self == nullptr) return; self->begin(); self->setValue((float)(r - 1)); self->end(); self->repaint(); });
}
void SSelect::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { auto i = w; i.deltaY = -w.deltaY; wheelMove(*this, i, shell); }

/* ---------------------------------------------------------------------------------- graphs --- */
void Graph::hold(std::initializer_list<int> ps) { for (int p : ps) if (p >= 0) { held.push_back(p); swtd::gestureBegin(shell.proc.param(p)); } }
void Graph::release() { for (int p : held) swtd::gestureEnd(shell.proc.param(p)); held.clear(); drag = -1; repaint(); }
void Graph::move(int p, float v) { if (p < 0) return; v = juce::jlimit(0.0f, 1.0f, v); if (v == shell.proc.value(p)) return; shell.proc.setValue(p, v); shell.touched(p); }

namespace {
juce::String sigOf(Shell &s, std::initializer_list<int> ps) { juce::String r; for (int p : ps) r << juce::String(s.proc.value(p), 4) << ","; return r; }

/* an oscillator's wave, two cycles; drag on it: CONTROL 1 and 2 */
class WaveGraph : public Graph
{
public:
    WaveGraph(Shell &s, bool second, Colour c) : Graph(s), two(second), colour(c) {}
    juce::String signature() const override { return two ? sigOf(shell, { P_O2_WAVE, P_O2_C1, P_O2_C2 }) : sigOf(shell, { P_O1_WAVE, P_O1_C1, P_O1_C2 }); }
    void paint(juce::Graphics &g) override
    {
        auto &P = shell.proc; auto b = getLocalBounds().toFloat(), p = b.reduced(16.0f, 22.0f);
        screen(g, b, colour); grid(g, p, 4, 4, colour);
        const int w = (int)std::lround(P.value(two ? P_O2_WAVE : P_O1_WAVE)); const float c1 = P.value(two ? P_O2_C1 : P_O1_C1), c2 = P.value(two ? P_O2_C2 : P_O1_C2);
        static const int as1[4] = { W1_SQUARE, W1_SAW, W1_TRI, W1_NOISE };
        const int k = two ? as1[juce::jlimit(0, 3, w)] : w; const int N = 420;
        juce::Path s; float last = 0;
        for (int i = 0; i <= N; i++) {
            const float t = (float)i / (float)N, v = osc1Shape(k, t * 2.0f + 0.0001f, i, c1, c2), x = p.getX() + p.getWidth() * t, y = p.getCentreY() - v * p.getHeight() * 0.46f;
            if (!i) s.startNewSubPath(x, y); else { if (std::abs(v - last) > 0.5f) s.lineTo(x, p.getCentreY() - last * p.getHeight() * 0.46f); s.lineTo(x, y); }
            last = v;
        }
        auto fill = s; fill.lineTo(p.getRight(), p.getCentreY()); fill.lineTo(p.getX(), p.getCentreY()); fill.closeSubPath();
        g.setColour(colour.withAlpha(0.07f)); g.fillPath(fill);
        glowStroke(g, s, colour, 2.4f, 0.8f);
        screenGlass(g, b);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        const int a = two ? P_O2_C1 : P_O1_C1, b = two ? P_O2_C2 : P_O1_C2;
        if (e.mods.isPopupMenu()) { shell.showHostMenu(a); return; }
        drag = 0; v1 = shell.proc.value(a); v2 = shell.proc.value(b); hold({ a, b });
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (drag < 0) return;
        move(two ? P_O2_C1 : P_O1_C1, v1 + (float)e.getDistanceFromDragStartX() / 260.0f); move(two ? P_O2_C2 : P_O1_C2, v2 - (float)e.getDistanceFromDragStartY() / 260.0f);
    }
    void mouseUp(const juce::MouseEvent &) override { if (drag >= 0) release(); }
private:
    bool two; Colour colour; float v1 = 0, v2 = 0;
};

class FilterGraph : public Graph
{
public:
    explicit FilterGraph(Shell &s) : Graph(s) { setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
    juce::String signature() const override { return sigOf(shell, { P_F_TYPE, P_F_SLOPE, P_F_CUT, P_F_RES, P_F_ENV }); }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedLeft(58).withTrimmedRight(22).withTrimmedTop(24).withTrimmedBottom(40); }
    static float hzMin() { return 20.0f; }
    float hx(float hz) const { auto p = plot(); return p.getX() + p.getWidth() * std::log(hz / hzMin()) / std::log(1100.0f); }
    float dy(float db) const { auto p = plot(); return p.getY() + p.getHeight() * (30.0f - db) / 78.0f; }
    static float cutHz(float v, int type) { const float f = JP_CUT_MID * std::exp2(jp_cut_oct(v)); return juce::jlimit(5.0f, type == FT_LPF ? 22000.0f : JP_CUT_HB_MAX, f); }
    float db(float f) const
    {
        auto &P = shell.proc; const int ty = (int)std::lround(P.value(P_F_TYPE)); const bool s24 = (int)std::lround(P.value(P_F_SLOPE)) == FS_24;
        const float fc = cutHz(P.value(P_F_CUT), ty), q = jp_q(P.value(P_F_RES)), w = f / fc, den = std::sqrt((1 - w * w) * (1 - w * w) + w * w / (q * q));
        float m = (ty == FT_LPF ? 1.0f : ty == FT_BPF ? w : w * w) / juce::jmax(1.0e-6f, den);
        m = s24 ? m * m * (JP_Q0 / q) : m * std::pow(JP_Q0 / q, 0.1f);
        return juce::jlimit(-60.0f, 60.0f, 20.0f * std::log10(juce::jmax(1.0e-6f, m)));
    }
    juce::Point<float> point() const { auto &P = shell.proc; auto p = plot(); const float fc = cutHz(P.value(P_F_CUT), (int)std::lround(P.value(P_F_TYPE))); return { juce::jlimit(p.getX(), p.getRight(), hx(fc)), juce::jlimit(p.getY() + 8.0f, p.getBottom(), dy(db(fc))) }; }
    void paint(juce::Graphics &g) override
    {
        auto &P = shell.proc; auto b = getLocalBounds().toFloat(), p = plot();
        screen(g, b, C_FLT);
        g.setFont(mono(17.0f));
        for (float f : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f }) {
            const float x = hx(f); g.setColour(C_FLT.withAlpha(0.08f)); g.drawLine(x, p.getY(), x, p.getBottom(), 0.8f);
            g.setColour(C_FLT.withAlpha(0.6f)); g.drawText(f >= 1000 ? juce::String((int)(f / 1000)) + "k" : juce::String((int)f), juce::Rectangle<float>(x - 30, p.getBottom() + 10, 60, 20), juce::Justification::centred);
        }
        for (int d = 24; d >= -48; d -= 12) {
            const float y = dy((float)d); g.setColour(C_FLT.withAlpha(d == 0 ? 0.2f : 0.08f)); g.drawLine(p.getX(), y, p.getRight(), y, 0.8f);
            if (d % 24 == 0) { g.setColour(C_FLT.withAlpha(0.6f)); g.drawText((d > 0 ? "+" : "") + juce::String(d), juce::Rectangle<float>(4, y - 10, 46, 20), juce::Justification::centredRight); }
        }
        const auto h = point();
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(b.reduced(2).toNearestInt());
        {   /* where the envelope takes it */
            const float o = jp_depth(jp_bip(P.value(P_F_ENV))) * JP_FENV_OCT;
            if (std::abs(o) > 0.05f) {
                const float x1 = juce::jlimit(p.getX(), p.getRight(), hx(juce::jlimit(5.0f, 40000.0f, cutHz(P.value(P_F_CUT), FT_LPF) * std::exp2(o))));
                g.setGradientFill(juce::ColourGradient(C_ENV.withAlpha(0.03f), h.x, 0, C_ENV.withAlpha(0.20f), x1 + (x1 == h.x ? 1.0f : 0.0f), 0, false));
                g.fillRect(juce::Rectangle<float>::leftTopRightBottom(juce::jmin(h.x, x1), p.getY(), juce::jmax(h.x, x1), p.getBottom()));
                dashed(g, { x1, p.getY() }, { x1, p.getBottom() }, C_ENV.withAlpha(0.7f));
                g.setFont(cond(20.0f)); g.setColour(C_ENV.withAlpha(0.9f)); g.drawText("ENV", juce::Rectangle<float>(x1 - (x1 > p.getRight() - 50 ? 52 : -8), p.getY() + 4, 44, 20), x1 > p.getRight() - 50 ? juce::Justification::centredRight : juce::Justification::centredLeft);
            }
        }
        g.reduceClipRegion(p.expanded(2, 4).toNearestInt());
        juce::Path c;
        for (int i = 0; i <= 360; i++) { const float t = (float)i / 360.0f, f = hzMin() * std::pow(1100.0f, t), x = p.getX() + p.getWidth() * t, y = dy(db(f)); if (!i) c.startNewSubPath(x, y); else c.lineTo(x, y); }
        auto fill = c; fill.lineTo(p.getRight(), p.getBottom() + 40); fill.lineTo(p.getX(), p.getBottom() + 40); fill.closeSubPath();
        g.setGradientFill(juce::ColourGradient(C_FLT.withAlpha(0.32f), 0, p.getY(), C_FLT.withAlpha(0.02f), 0, p.getBottom(), false)); g.fillPath(fill);
        glowStroke(g, c, C_FLT, 3.0f);
        dashed(g, { h.x, p.getY() }, { h.x, p.getBottom() }, C_FLT.withAlpha(0.35f));
        handle(g, h, C_FLT.interpolatedWith(WHITE, 0.4f), hover == 0 || drag == 0);
    }
    void paintOverChildren(juce::Graphics &g) override { screenGlass(g, getLocalBounds().toFloat()); }
    void mouseMove(const juce::MouseEvent &e) override { const int n = e.position.getDistanceFrom(point()) < 34 ? 0 : -1; if (n != hover) { hover = n; repaint(); } }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) { shell.showHostMenu(P_F_CUT); return; }
        drag = 0; v1 = shell.proc.value(P_F_CUT); v2 = shell.proc.value(P_F_RES); hold({ P_F_CUT, P_F_RES }); repaint();
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (drag < 0) return;
        const float k = e.mods.isShiftDown() ? 0.2f : 1.0f; auto p = plot();
        const float perStep = p.getWidth() / std::log2(1100.0f) * 127.0f / JP_STEPS_OCT;            /* (the point stays under the mouse) */
        move(P_F_CUT, v1 + k * (float)e.getDistanceFromDragStartX() / perStep); move(P_F_RES, v2 - k * (float)e.getDistanceFromDragStartY() / (0.62f * p.getHeight()));
    }
    void mouseUp(const juce::MouseEvent &) override { if (drag >= 0) release(); }
private:
    float v1 = 0, v2 = 0;
};

/* an ADSR as a shape: its corners to drag */
class EnvGraph : public Graph
{
public:
    EnvGraph(Shell &s, bool filter) : Graph(s), flt(filter), colour(filter ? C_ENV : C_AMP) { for (int k = 0; k < 4; k++) ps[k] = (filter ? std::array<int, 4>{ P_F_A, P_F_D, P_F_S, P_F_R } : std::array<int, 4>{ P_A_A, P_A_D, P_A_S, P_A_R })[(size_t)k]; }
    juce::String signature() const override { return sigOf(shell, { ps[0], ps[1], ps[2], ps[3] }); }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced(24.0f, 22.0f); }
    float seg() const { return plot().getWidth() * 0.255f; }
    std::array<juce::Point<float>, 4> pts() const
    {
        auto &P = shell.proc; auto p = plot(); const float s = p.getBottom() - P.value(ps[2]) * p.getHeight(), xa = p.getX() + 4 + P.value(ps[0]) * seg(), xd = xa + 10 + P.value(ps[1]) * seg(), xs = p.getRight() - seg() - 10;
        return { { { xa, p.getY() }, { xd, s }, { xs, s }, { xs + 10 + P.value(ps[3]) * seg(), p.getBottom() } } };
    }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat(), p = plot(); screen(g, b, colour); grid(g, p, 12, 4, colour);
        const auto h = pts(); juce::Path s; s.startNewSubPath(p.getX() + 4, p.getBottom());
        /* (attack: heading for a quarter above the top, as the engine does; decay and release fall off) */
        for (int i = 1; i <= 24; i++) { const float t = (float)i / 24.0f, v = 1.25f * (1 - std::exp(-1.609f * t)); s.lineTo(p.getX() + 4 + (h[0].x - p.getX() - 4) * t, p.getBottom() - juce::jmin(1.0f, v) * p.getHeight()); }
        auto fall = [&](juce::Point<float> a, juce::Point<float> z) { for (int i = 1; i <= 32; i++) { const float t = (float)i / 32.0f, e = (1 - std::exp(-4.5f * t)) / (1 - std::exp(-4.5f)); s.lineTo(a.x + (z.x - a.x) * t, a.y + (z.y - a.y) * e); } };
        fall(h[0], h[1]); s.lineTo(h[2]); fall(h[2], h[3]);
        auto fill = s; fill.lineTo(h[3].x, p.getBottom()); fill.closeSubPath();
        g.setGradientFill(juce::ColourGradient(colour.withAlpha(0.28f), 0, p.getY(), colour.withAlpha(0.03f), 0, p.getBottom(), false)); g.fillPath(fill);
        dashed(g, { h[2].x, p.getY() }, { h[2].x, p.getBottom() }, colour.withAlpha(0.35f));
        g.setFont(cond(19.0f)); g.setColour(colour.withAlpha(0.65f)); g.drawText("KEY UP", juce::Rectangle<float>(p.getRight() - 90, p.getY() - 4, 90, 20), juce::Justification::centredRight);
        glowStroke(g, s, colour, 2.8f);
        for (int k = 0; k < 4; k++) handle(g, h[(size_t)k], colour.interpolatedWith(WHITE, 0.3f), hover == k || drag == k);
        screenGlass(g, b);
    }
    int at(juce::Point<float> m) const { const auto h = pts(); int best = -1; float bd = 34.0f; for (int k = 0; k < 4; k++) { const float d = m.getDistanceFrom(h[(size_t)k]); if (d < bd) { bd = d; best = k; } } return best; }
    void mouseMove(const juce::MouseEvent &e) override { const int n = at(e.position); if (n != hover) { hover = n; setMouseCursor(n >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
    int px(int k) const { return k == 0 ? ps[0] : k == 1 ? ps[1] : k == 3 ? ps[3] : -1; }
    int py(int k) const { return k == 1 || k == 2 ? ps[2] : -1; }
    void mouseDown(const juce::MouseEvent &e) override
    {
        const int k = at(e.position); if (k < 0) return;
        if (e.mods.isPopupMenu()) { shell.showHostMenu(px(k) >= 0 ? px(k) : py(k)); return; }
        drag = k; v1 = px(k) >= 0 ? shell.proc.value(px(k)) : 0; v2 = py(k) >= 0 ? shell.proc.value(py(k)) : 0; hold({ px(k), py(k) }); repaint();
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (drag < 0) return;
        const float k = e.mods.isShiftDown() ? 0.2f : 1.0f;
        move(px(drag), v1 + k * (float)e.getDistanceFromDragStartX() / seg()); move(py(drag), v2 - k * (float)e.getDistanceFromDragStartY() / plot().getHeight());
    }
    void mouseUp(const juce::MouseEvent &) override { if (drag >= 0) release(); }
private:
    bool flt; Colour colour; int ps[4]; float v1 = 0, v2 = 0;
};

/* the arpeggio's sixteen steps: how long each sounds, the one playing lit */
class StepGraph : public Graph
{
public:
    explicit StepGraph(Shell &s) : Graph(s) { setInterceptsMouseClicks(false, false); }
    juce::String signature() const override { return sigOf(shell, { P_ARP_BEAT, P_ARP_ON }) + juce::String(shell.proc.arpStep.load()); }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat(); screen(g, b, C_ARP);
        const float *gt = jp_beat_gates((int)std::lround(shell.proc.value(P_ARP_BEAT))); const bool on = shell.proc.value(P_ARP_ON) > 0.5f; const int now = shell.proc.arpStep.load();
        auto in = b.reduced(12.0f, 12.0f); const float cw = in.getWidth() / 16.0f;
        for (int k = 0; k < 16; k++) {
            juce::Rectangle<float> c(in.getX() + cw * (float)k + 2.0f, in.getY(), cw - 4.0f, in.getHeight());
            g.setColour(Colour(0xff111a26).brighter(k % 4 == 0 ? 0.12f : 0.0f)); g.fillRoundedRectangle(c, 3.0f);
            const float v = juce::jlimit(0.0f, 1.0f, gt[k]); if (v <= 0) continue;
            auto l = c.withTop(c.getBottom() - c.getHeight() * (0.2f + 0.8f * v)); const bool cur = on && (now & 15) == k && now >= 0;
            if (cur) { g.setColour(C_ARP.withAlpha(0.2f)); g.fillRoundedRectangle(l.expanded(4), 5.0f); }
            g.setGradientFill(juce::ColourGradient(C_ARP.withAlpha(cur ? 1.0f : on ? 0.62f : 0.34f), 0, l.getY(), C_ARP.withAlpha(cur ? 0.7f : on ? 0.25f : 0.12f), 0, l.getBottom(), false)); g.fillRoundedRectangle(l, 3.0f);
        }
        screenGlass(g, b);
    }
};
} // namespace

/* ------------------------------------------------------------------------------------ view --- */
StudioView::StudioView(Shell &s) : shell(s) { setSize((int)W, (int)H); build(); }

SKnob *StudioView::knob(int p, const juce::String &label, float cx, float cy, float d, Colour c)
{
    auto *k = new SKnob(shell, [p] { return p; }, label, c, d);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    const float w = juce::jmax(d + 40.0f, 124.0f);
    k->setBounds((int)std::lround(cx - w * 0.5f), (int)std::lround(cy - d * 0.5f - 16.0f), (int)w, (int)(d + 16.0f + 58.0f));
    return k;
}
SFader *StudioView::fader(int p, const juce::String &label, float cx, float y, float h, Colour c)
{
    auto *k = new SFader(shell, [p] { return p; }, label, c);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    k->setBounds((int)std::lround(cx - 52.0f), (int)std::lround(y - 18.0f), 104, (int)std::lround(h + 86.0f));
    return k;
}
SChoice *StudioView::choice(int p, const juce::String &label, juce::StringArray names, juce::Rectangle<float> r, Colour c)
{
    auto *k = new SChoice(shell, [p] { return p; }, label, std::move(names), c);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k); k->setBounds(r.toNearestInt());
    return k;
}
SSelect *StudioView::select(int p, const juce::String &label, juce::Rectangle<float> r, Colour c)
{
    auto *k = new SSelect(shell, [p] { return p; }, label, c);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k); k->setBounds(r.toNearestInt());
    labels.push_back({ r.withY(r.getY() - 27.0f).withHeight(24.0f).withTrimmedLeft(3.0f), label.toUpperCase(), 21.0f, DIM, 0 });
    return k;
}
void StudioView::button(const juce::String &t, juce::Rectangle<float> r, Colour c, std::function<void()> f, std::function<bool()> lit)
{
    auto *b = new GlassButton(t, std::move(f), c, std::move(lit));
    owned.emplace_back(b); addAndMakeVisible(b); b->setBounds(r.toNearestInt());
}
template <class T, class... A> T *StudioView::graph(juce::Rectangle<float> r, A &&...a)
{
    auto *k = new T(shell, std::forward<A>(a)...);
    owned.emplace_back(k); addAndMakeVisible(k); graphs.push_back(k); k->setBounds(r.toNearestInt());
    return k;
}

void StudioView::build()
{
    auto &P = shell.proc;
    const float ya = 136, ha = 404, yb = 560, hb = 496, yc = 1076, hc = 456;       /* (three rows, 20 between them) */
    auto card = [&](float x, float y, float w, float h, const char *t, const char *code, Colour c) { cards.push_back({ { x, y, w, h }, t, code, c }); };

    /* ---- the bar ---- */
    patchBox = { 560, 26, 1000, 84 };
    button("<", { 474, 26, 76, 84 }, C_FLT, [this] { shell.stepPatch(-1); });
    button(">", { 1570, 26, 76, 84 }, C_FLT, [this] { shell.stepPatch(1); });
    button("WRITE", { 1686, 26, 200, 84 }, C_FLT, [this] { shell.startWrite(); });
    button("COMPARE", { 1898, 26, 220, 84 }, C_ENV, [this] { shell.proc.toggleCompare(); shell.lastTouched = -1; shell.message.clear(); }, [&P] { return P.comparing; });
    button("PANEL", { 2492, 26, 200, 84 }, C_FLT, [this] { shell.setStudio(false); });

    /* ---- OSC 1, OSC 2 ---- */
    {
        const float x = 28, w = 640;
        card(x, ya, w, ha, "OSC 1", "01", C_O1);
        choice(P_O1_WAVE, "wave", { "SUPER", "TRI MOD", "NOISE", "FDBK", "~square", "~saw", "~tri" }, { x + 20, ya + 62, w - 40, 58 }, C_O1);
        graph<WaveGraph>({ x + 20, ya + 138, 270, 246 }, false, C_O1);
        auto *a = knob(P_O1_C1, "control 1", x + 378, ya + 234, 96, C_O1), *b = knob(P_O1_C2, "control 2", x + 540, ya + 234, 96, C_O1);
        a->shownName = [this] { return shell.context(P_O1_C1); }; b->shownName = [this] { return shell.context(P_O1_C2); };
    }
    {
        const float x = 688, w = 800;
        card(x, ya, w, ha, "OSC 2", "02", C_O2);
        choice(P_O2_WAVE, "wave", { "~square", "~saw", "~tri", "NOISE" }, { x + 20, ya + 62, 440, 58 }, C_O2);
        choice(P_O2_SYNC, "sync", { "SYNC" }, { x + 480, ya + 62, 140, 58 }, C_O2);
        choice(P_RING, "ring", { "RING" }, { x + 640, ya + 62, 140, 58 }, C_O2);
        graph<WaveGraph>({ x + 20, ya + 138, 230, 246 }, true, C_O2);
        const char *n[4] = { "range", "fine", "control 1", "control 2" }; const int q[4] = { P_O2_RANGE, P_O2_FINE, P_O2_C1, P_O2_C2 };
        SKnob *k[4]; for (int i = 0; i < 4; i++) k[i] = knob(q[i], n[i], x + 323 + (float)i * 130.0f, ya + 238, 82, C_O2);
        k[2]->shownName = [this] { return shell.context(P_O2_C1); }; k[3]->shownName = [this] { return shell.context(P_O2_C2); };
    }
    /* ---- MIX + PITCH ---- */
    {
        const float x = 1508, w = 560;
        card(x, ya, w, ha, "MIX + PITCH", "03", C_MIX);
        choice(P_SHIFT, "osc shift", { "-2", "-1", "0", "+1", "+2" }, { x + 20, ya + 62, w - 40, 58 }, C_MIX);
        knob(P_BALANCE, "balance", x + 110, ya + 172, 58, C_MIX); knob(P_XMOD, "x-mod", x + 280, ya + 172, 58, C_MIX); knob(P_P_LFO1, "lfo 1", x + 450, ya + 172, 58, C_L1);
        knob(P_P_ENV, "env depth", x + 110, ya + 304, 58, C_ENV); knob(P_P_A, "attack", x + 280, ya + 304, 58, C_ENV); knob(P_P_D, "decay", x + 450, ya + 304, 58, C_ENV);
    }
    /* ---- OUTPUT ---- */
    {
        const float x = 2088, w = 604;
        card(x, ya, w, ha, "OUTPUT", "04", C_FLT);
        auto *sc = new Scope(P); owned.emplace_back(sc); addAndMakeVisible(sc); live.push_back(sc); sc->setBounds((int)x + 20, (int)ya + 62, 390, 208);
        knob(P_VOLUME, "volume", x + 508, ya + 134, 92, C_O1); knob(P_TUNE, "tune", x + 508, ya + 302, 56, C_O1);
        labels.push_back({ { x + 23, ya + 284, 200, 24 }, "VOICES", 21.0f, DIM, 0 });
        choice(P_VOICES, "voices", { "4", "6", "8", "10", "12", "16" }, { x + 20, ya + 314, 390, 58 }, C_VOICE);
    }
    /* ---- FILTER ---- */
    {
        const float x = 28, w = 1060;
        card(x, yb, w, hb, "FILTER", "05", C_FLT);
        graph<FilterGraph>({ x + 20, yb + 62, 640, hb - 82 });
        choice(P_F_TYPE, "type", { "HPF", "BPF", "LPF" }, { x + 680, yb + 62, 210, 58 }, C_FLT);
        choice(P_F_SLOPE, "slope", { "-12", "-24" }, { x + 900, yb + 62, 140, 58 }, C_FLT);
        knob(P_F_CUT, "cutoff", x + 775, yb + 208, 96, C_FLT); knob(P_F_RES, "resonance", x + 945, yb + 208, 96, C_FLT);
        knob(P_F_KEY, "key follow", x + 740, yb + 376, 66, C_FLT); knob(P_F_LFO1, "lfo 1", x + 860, yb + 376, 66, C_L1); knob(P_F_VEL, "velocity", x + 980, yb + 376, 66, C_ENV);
    }
    /* ---- the envelopes: the shape, its faders under it ---- */
    {
        const float x = 1108, w = 720;
        card(x, yb, w, hb, "FILTER ENVELOPE", "06", C_ENV);
        graph<EnvGraph>({ x + 20, yb + 62, w - 40, 190 }, true);
        const int q[5] = { P_F_A, P_F_D, P_F_S, P_F_R, P_F_ENV }; const char *n[5] = { "attack", "decay", "sustain", "release", "depth" };
        for (int k = 0; k < 5; k++) fader(q[k], n[k], x + w * 0.5f + ((float)k - 2.0f) * 134.0f, yb + 282, 134, C_ENV);
    }
    {
        const float x = 1848, w = 844;
        card(x, yb, w, hb, "AMP", "07", C_AMP);
        graph<EnvGraph>({ x + 20, yb + 62, w - 40, 190 }, false);
        const int q[7] = { P_A_A, P_A_D, P_A_S, P_A_R, P_A_LEVEL, P_A_VEL, P_A_LFO1 }; const char *n[7] = { "attack", "decay", "sustain", "release", "level", "velocity", "lfo 1" };
        for (int k = 0; k < 7; k++) fader(q[k], n[k], x + w * 0.5f + ((float)k - 3.0f) * 114.0f, yb + 282, 134, k == 6 ? C_L1 : C_AMP);
    }
    /* ---- the LFOs ---- */
    for (int l = 0; l < 2; l++) {
        const float x = l ? 448.0f : 28.0f, w = 400; const Colour c = l ? C_L2 : C_L1;
        card(x, yc, w, hc, l ? "LFO 2" : "LFO 1", l ? "09" : "08", c);
        auto *lamp = new LfoLamp(P, l, c); owned.emplace_back(lamp); addAndMakeVisible(lamp); live.push_back(lamp); lamp->setBounds((int)(x + w) - 58, (int)yc + 12, 40, 40);
    }
    choice(P_L1_WAVE, "wave", { "~tri", "~saw", "~square", "S&H" }, { 48, yc + 62, 360, 58 }, C_L1);
    knob(P_L1_RATE, "rate", 138, yc + 208, 92, C_L1); knob(P_L1_FADE, "fade", 318, yc + 208, 92, C_L1);
    select(P_L1_SYNC, "tempo", { 48, yc + 374, 360, 58 }, C_L1);
    knob(P_L2_RATE, "rate", 558, yc + 132, 84, C_L2); knob(P_L2_PITCH, "pitch", 738, yc + 132, 84, C_L2);
    knob(P_L2_FILTER, "filter", 558, yc + 322, 84, C_L2); knob(P_L2_AMP, "amp", 738, yc + 322, 84, C_L2);
    /* ---- VOICE ---- */
    {
        const float x = 868, w = 560, bw = 122.5f;
        card(x, yc, w, hc, "VOICE", "10", C_VOICE);
        const int q[4] = { P_MONO, P_LEGATO, P_UNISON, P_PORTA }; const char *n[4] = { "MONO", "LEGATO", "UNISON", "GLIDE" };
        for (int k = 0; k < 4; k++) choice(q[k], juce::String(n[k]).toLowerCase(), { n[k] }, { x + 20 + (float)k * (bw + 10), yc + 62, bw, 58 }, C_VOICE);
        knob(P_UNI_DETUNE, "detune", x + 110, yc + 190, 72, C_VOICE); knob(P_PORTA_TIME, "glide time", x + 280, yc + 190, 72, C_VOICE); knob(P_BEND, "bend", x + 450, yc + 190, 72, C_VOICE);
        knob(P_WHEEL_LFO, "wheel vibrato", x + 110, yc + 344, 72, C_L1); knob(P_AT_CUT, "a.touch cutoff", x + 280, yc + 344, 72, C_FLT); knob(P_VCM, "vcm", x + 450, yc + 344, 72, C_ENV);
    }
    /* ---- EFFECTS ---- */
    {
        const float x = 1448, w = 740, hw = 340;
        card(x, yc, w, hc, "EFFECTS", "11", C_FX);
        select(P_MFX_TYPE, "multi-fx", { x + 20, yc + 86, hw, 58 }, C_FX);
        knob(P_MFX_LEVEL, "level", x + 20 + hw * 0.5f, yc + 212, 80, C_FX); knob(P_BASS, "bass", x + 105, yc + 352, 64, C_ENV); knob(P_TREBLE, "treble", x + 275, yc + 352, 64, C_ENV);
        const float x2 = x + 380;
        select(P_DLY_TYPE, "delay", { x2, yc + 86, 204, 58 }, C_MIX); select(P_DLY_SYNC, "tempo", { x2 + 214, yc + 86, 126, 58 }, C_MIX);
        knob(P_DLY_LEVEL, "level", x2 + hw * 0.5f, yc + 212, 80, C_MIX); knob(P_DLY_TIME, "time", x2 + 85, yc + 352, 64, C_MIX); knob(P_DLY_FB, "feedback", x2 + 255, yc + 352, 64, C_MIX);
    }
    /* ---- ARPEGGIATOR ---- */
    {
        const float x = 2208, w = 484, bw = 141.0f;
        card(x, yc, w, hc, "ARPEGGIATOR", "12", C_ARP);
        const int q[3] = { P_ARP_ON, P_ARP_HOLD, P_ARP_SYNC }; const char *n[3] = { "ON", "HOLD", "HOST SYNC" };
        for (int k = 0; k < 3; k++) choice(q[k], juce::String(n[k]).toLowerCase(), { n[k] }, { x + 20 + (float)k * (bw + 10.5f), yc + 62, bw, 58 }, C_ARP);
        graph<StepGraph>({ x + 20, yc + 134, w - 40, 70 });
        select(P_ARP_MODE, "mode", { x + 20, yc + 240, 217, 58 }, C_ARP); select(P_ARP_BEAT, "beat", { x + 247, yc + 240, 217, 58 }, C_ARP);
        select(P_ARP_RANGE, "range", { x + 20, yc + 334, 217, 58 }, C_ARP);
        knob(P_ARP_TEMPO, "tempo", x + 355.5f, yc + 346, 60, C_ARP);
    }
}

juce::String StudioView::barSignature() const
{
    auto &S = shell; const juce::uint32 now = juce::Time::getMillisecondCounter();
    juce::String s; s << S.proc.currentPatch() << S.proc.getProgramName(S.proc.currentPatch()) << (S.proc.comparing ? "c" : "");
    if (S.message.isNotEmpty() && now - S.messageAt < 2500) s << S.message << S.message2;
    else if (S.lastTouched >= 0 && now - S.touchedAt < 2500) s << S.lastTouched << valueOf(S, S.lastTouched);
    return s;
}

void StudioView::paint(juce::Graphics &g)
{
    auto &S = shell; auto &P = S.proc;
    const float need = juce::jlimit(0.5f, 2.0f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f);
    if (!backdrop.isValid() || backdropScale < need - 0.01f) { backdrop = makeBackdrop(need); backdropScale = need; }
    g.drawImage(backdrop, juce::Rectangle<float>(0, 0, W, H), juce::RectanglePlacement::stretchToFit);
    g.setGradientFill(juce::ColourGradient(Colour(0xb0040810), 0, 0, Colour(0x30040810), 0, 124, false)); g.fillRect(0.0f, 0.0f, W, 124.0f);
    g.setFont(Fonts::get().heading(62.0f)); glowText(g, "YR-1998", { 32, 18, 420, 64 }, juce::Justification::centredLeft, jp_theme::BRAND, 0.9f);
    g.setFont(cond(23.0f)); g.setColour(TXT.withAlpha(0.7f)); g.drawText("VIRTUAL ANALOG  /  STUDIO VIEW", juce::Rectangle<float>(35, 84, 420, 26), juce::Justification::centredLeft);
    {   /* the patch */
        auto r = patchBox; screen(g, r, C_ENV);
        const juce::uint32 now = juce::Time::getMillisecondCounter(); const int prog = P.currentPatch();
        const bool msg = S.message.isNotEmpty() && now - S.messageAt < 2500, moved = !msg && S.lastTouched >= 0 && now - S.touchedAt < 2500;
        g.setFont(cond(21.0f)); g.setColour(C_ENV.withAlpha(0.7f));
        g.drawText(prog < JP_NPRESETS ? juce::String(JP_PRESETS[prog].category).toUpperCase() : juce::String("USER"), r.reduced(20, 10), juce::Justification::topLeft);
        g.drawText(P.comparing ? juce::String("COMPARE") : S.programNumber(prog), r.reduced(20, 10), juce::Justification::topRight);
        g.setFont(cond(43.0f));
        glowText(g, (msg ? S.message.trim() : P.getProgramName(prog)).toUpperCase(), r.reduced(20, 6).withTrimmedTop(26), juce::Justification::centredLeft, C_ENV.interpolatedWith(WHITE, 0.15f), 1.2f);
        if (moved) { g.setFont(mono(21.0f)); g.setColour(C_FLT.withAlpha(0.95f)); g.drawText(juce::String(jp_param_info(S.lastTouched)->display) + "  " + valueOf(S, S.lastTouched), r.reduced(20, 8), juce::Justification::bottomRight); }
        else if (msg) { g.setFont(mono(21.0f)); g.setColour(C_FLT.withAlpha(0.95f)); g.drawText(S.message2.trim(), r.reduced(20, 8), juce::Justification::bottomRight); }
        screenGlass(g, r);
    }
    for (auto &c : cards) {
        g.setColour(Colour(0x50000000)); g.fillRoundedRectangle(c.r.translated(0, 5).expanded(2), 14.0f);
        g.setColour(GLASS); g.fillRoundedRectangle(c.r, 12.0f);
        g.setGradientFill(juce::ColourGradient(c.c.withAlpha(0.085f), c.r.getX(), c.r.getY(), c.c.withAlpha(0.0f), c.r.getX() + 180, c.r.getY() + 260, false)); g.fillRoundedRectangle(c.r, 12.0f);
        juce::ColourGradient ed(c.c.withAlpha(0.60f), c.r.getX(), c.r.getY(), Colour(0xff2a3747), c.r.getX() + c.r.getWidth() * 0.55f, c.r.getY() + 70, false);
        g.setGradientFill(ed); g.drawRoundedRectangle(c.r.reduced(0.7f), 12.0f, 1.4f);
        juce::Path bar; bar.startNewSubPath(c.r.getX() + 24, c.r.getY() + 21); bar.lineTo(c.r.getX() + 24, c.r.getY() + 45); glowStroke(g, bar, c.c, 4.0f, 0.8f);
        g.setFont(cond(31.0f)); g.setColour(TXT); g.drawText(c.title, juce::Rectangle<float>(c.r.getX() + 38, c.r.getY() + 14, 400, 38), juce::Justification::centredLeft);
    }
    for (auto &l : labels) { g.setFont(cond(l.size)); g.setColour(l.c); g.drawText(l.s, l.r, l.just ? juce::Justification::centred : juce::Justification::centredLeft); }
}
void StudioView::mouseDown(const juce::MouseEvent &e)
{
    if (!patchBox.contains(e.position) || e.mods.isPopupMenu()) return;
    shell.choosePatch(this, patchArea());
}
void StudioView::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    if (!patchBox.contains(e.position)) return;
    if (const int d = swtd::wheelSteps(this, w)) shell.stepPatch(-d);
}
void StudioView::tick()
{
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *q : graphs) q->tick();
    for (auto *l : live) l->repaint();
    auto n = barSignature();
    if (n != barSig) {
        /* (the wave chosen names the two controls beside it) */
        barSig = n; repaint(patchArea().expanded(4));
        for (auto &o : owned) if (dynamic_cast<GlassButton *>(o.get())) o->repaint();
        for (auto *c : controls) if (auto *k = dynamic_cast<SKnob *>(c)) if (k->shownName) k->repaint();
    }
}
