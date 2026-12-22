/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* What the panel's parts do: the fonts, the controls (knobs, the VALUE dial, keys, LED lists), the LCD and what it
 * shows, the patches (the list, stepping, WRITE, COMPARE), the window (its size kept). */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "PatchFolderIO.h"
#include "BinaryData.h"
#include "Art.h"
#include "Theme.h"
#include <cmath>

using namespace jp_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
/* the VFD's font: 5 x 7 dots, ASCII 32 .. 126, a column a byte, the top dot the lowest bit */
const uint8_t F57[95][5] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x5F, 0x00, 0x00 }, { 0x00, 0x07, 0x00, 0x07, 0x00 }, { 0x14, 0x7F, 0x14, 0x7F, 0x14 },
    { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, { 0x23, 0x13, 0x08, 0x64, 0x62 }, { 0x36, 0x49, 0x56, 0x20, 0x50 }, { 0x00, 0x08, 0x07, 0x03, 0x00 },
    { 0x00, 0x1C, 0x22, 0x41, 0x00 }, { 0x00, 0x41, 0x22, 0x1C, 0x00 }, { 0x2A, 0x1C, 0x7F, 0x1C, 0x2A }, { 0x08, 0x08, 0x3E, 0x08, 0x08 },
    { 0x00, 0x80, 0x70, 0x30, 0x00 }, { 0x08, 0x08, 0x08, 0x08, 0x08 }, { 0x00, 0x00, 0x60, 0x60, 0x00 }, { 0x20, 0x10, 0x08, 0x04, 0x02 },
    { 0x3E, 0x51, 0x49, 0x45, 0x3E }, { 0x00, 0x42, 0x7F, 0x40, 0x00 }, { 0x72, 0x49, 0x49, 0x49, 0x46 }, { 0x21, 0x41, 0x49, 0x4D, 0x33 },
    { 0x18, 0x14, 0x12, 0x7F, 0x10 }, { 0x27, 0x45, 0x45, 0x45, 0x39 }, { 0x3C, 0x4A, 0x49, 0x49, 0x31 }, { 0x41, 0x21, 0x11, 0x09, 0x07 },
    { 0x36, 0x49, 0x49, 0x49, 0x36 }, { 0x46, 0x49, 0x49, 0x29, 0x1E }, { 0x00, 0x00, 0x14, 0x00, 0x00 }, { 0x00, 0x40, 0x34, 0x00, 0x00 },
    { 0x00, 0x08, 0x14, 0x22, 0x41 }, { 0x14, 0x14, 0x14, 0x14, 0x14 }, { 0x00, 0x41, 0x22, 0x14, 0x08 }, { 0x02, 0x01, 0x59, 0x09, 0x06 },
    { 0x3E, 0x41, 0x5D, 0x59, 0x4E }, { 0x7C, 0x12, 0x11, 0x12, 0x7C }, { 0x7F, 0x49, 0x49, 0x49, 0x36 }, { 0x3E, 0x41, 0x41, 0x41, 0x22 },
    { 0x7F, 0x41, 0x41, 0x41, 0x3E }, { 0x7F, 0x49, 0x49, 0x49, 0x41 }, { 0x7F, 0x09, 0x09, 0x09, 0x01 }, { 0x3E, 0x41, 0x41, 0x51, 0x73 },
    { 0x7F, 0x08, 0x08, 0x08, 0x7F }, { 0x00, 0x41, 0x7F, 0x41, 0x00 }, { 0x20, 0x40, 0x41, 0x3F, 0x01 }, { 0x7F, 0x08, 0x14, 0x22, 0x41 },
    { 0x7F, 0x40, 0x40, 0x40, 0x40 }, { 0x7F, 0x02, 0x1C, 0x02, 0x7F }, { 0x7F, 0x04, 0x08, 0x10, 0x7F }, { 0x3E, 0x41, 0x41, 0x41, 0x3E },
    { 0x7F, 0x09, 0x09, 0x09, 0x06 }, { 0x3E, 0x41, 0x51, 0x21, 0x5E }, { 0x7F, 0x09, 0x19, 0x29, 0x46 }, { 0x26, 0x49, 0x49, 0x49, 0x32 },
    { 0x03, 0x01, 0x7F, 0x01, 0x03 }, { 0x3F, 0x40, 0x40, 0x40, 0x3F }, { 0x1F, 0x20, 0x40, 0x20, 0x1F }, { 0x3F, 0x40, 0x38, 0x40, 0x3F },
    { 0x63, 0x14, 0x08, 0x14, 0x63 }, { 0x03, 0x04, 0x78, 0x04, 0x03 }, { 0x61, 0x59, 0x49, 0x4D, 0x43 }, { 0x00, 0x7F, 0x41, 0x41, 0x41 },
    { 0x02, 0x04, 0x08, 0x10, 0x20 }, { 0x00, 0x41, 0x41, 0x41, 0x7F }, { 0x04, 0x02, 0x01, 0x02, 0x04 }, { 0x40, 0x40, 0x40, 0x40, 0x40 },
    { 0x00, 0x03, 0x07, 0x08, 0x00 }, { 0x20, 0x54, 0x54, 0x78, 0x40 }, { 0x7F, 0x28, 0x44, 0x44, 0x38 }, { 0x38, 0x44, 0x44, 0x44, 0x28 },
    { 0x38, 0x44, 0x44, 0x28, 0x7F }, { 0x38, 0x54, 0x54, 0x54, 0x18 }, { 0x00, 0x08, 0x7E, 0x09, 0x02 }, { 0x18, 0xA4, 0xA4, 0x9C, 0x78 },
    { 0x7F, 0x08, 0x04, 0x04, 0x78 }, { 0x00, 0x44, 0x7D, 0x40, 0x00 }, { 0x20, 0x40, 0x40, 0x3D, 0x00 }, { 0x7F, 0x10, 0x28, 0x44, 0x00 },
    { 0x00, 0x41, 0x7F, 0x40, 0x00 }, { 0x7C, 0x04, 0x78, 0x04, 0x78 }, { 0x7C, 0x08, 0x04, 0x04, 0x78 }, { 0x38, 0x44, 0x44, 0x44, 0x38 },
    { 0xFC, 0x18, 0x24, 0x24, 0x18 }, { 0x18, 0x24, 0x24, 0x18, 0xFC }, { 0x7C, 0x08, 0x04, 0x04, 0x08 }, { 0x48, 0x54, 0x54, 0x54, 0x24 },
    { 0x04, 0x04, 0x3F, 0x44, 0x24 }, { 0x3C, 0x40, 0x40, 0x20, 0x7C }, { 0x1C, 0x20, 0x40, 0x20, 0x1C }, { 0x3C, 0x40, 0x30, 0x40, 0x3C },
    { 0x44, 0x28, 0x10, 0x28, 0x44 }, { 0x4C, 0x90, 0x90, 0x90, 0x7C }, { 0x44, 0x64, 0x54, 0x4C, 0x44 }, { 0x00, 0x08, 0x36, 0x41, 0x00 },
    { 0x00, 0x00, 0x77, 0x00, 0x00 }, { 0x00, 0x41, 0x36, 0x08, 0x00 }, { 0x02, 0x01, 0x02, 0x04, 0x02 },
};
float physScale(juce::Graphics &g) { return juce::jlimit(1.0f, 3.0f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f); }
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->label = juce::Typeface::createSystemTypefaceFor(BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
        fonts->title = juce::Typeface::createSystemTypefaceFor(BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
        fonts->ui = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
UiResources::~UiResources() { Fonts::release(); jp_art::releaseCaches(); releasePanelImages(); }
/* (large, clear print from the start - the Prophet-5 plugin's readability as the measure) */
juce::Font Fonts::print(float h) const { return juce::Font(juce::FontOptions(label).withHeight(h * 1.15f)).withExtraKerningFactor(0.02f); }
juce::Font Fonts::heading(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h)).withExtraKerningFactor(0.04f); }
juce::Font Fonts::text(float h) const { return juce::Font(juce::FontOptions(ui).withHeight(h)).withExtraKerningFactor(0.03f); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Shell &s, std::function<int()> t, juce::String l) : label(std::move(l)), target(std::move(t)), shell(s) {}

float Control::value() const { int i = index(); return i >= 0 ? shell.proc.value(i) : 0.5f; }
float Control::norm() const
{
    int i = index();
    if (i < 0) return 0.5f;
    float m = jp_param_max(i);
    return m > 0 ? value() / m : 0.0f;
}
void Control::setValue(float v)
{
    int i = index();
    if (i < 0) return;
    shell.proc.setValue(i, v);
    shell.touched(i);
}
void Control::setNorm(float f)
{
    int i = index();
    if (i < 0) return;
    f = juce::jlimit(0.0f, 1.0f, f);
    float m = jp_param_max(i);
    auto k = jp_param_info(i)->kind;
    setValue(k == PK_CHOICE || k == PK_SWITCH ? std::round(f * m) : f * m);
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    shell.showHostMenu(index());
    return true;
}
void Control::begin() { int i = index(); if (i >= 0) { swtd::gestureBegin(shell.proc.param(i)); shell.touched(i); } }
void Control::end() { int i = index(); if (i >= 0) swtd::gestureEnd(shell.proc.param(i)); }
bool Control::changed()
{
    float v = value();
    int i = index();
    if (v == drawn && i == drawnIndex) return false;
    drawn = v; drawnIndex = i;
    return true;
}
void Control::resetToDefault()
{
    int i = index();
    if (i < 0) return;
    auto *p = shell.proc.param(i);
    begin();
    setValue(p->convertFrom0to1(p->getDefaultValue()));
    end();
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Shell &s, std::function<int()> t, juce::String l, float d)
    : Control(s, std::move(t), std::move(l)), diameter(d), seed((juce::uint32)label.hashCode() * 2654435761u) {}

void Knob::paint(juce::Graphics &g)
{
    float sc = physScale(g);
    auto img = jp_art::jpKnob(diameter, seed, sc);
    float size = diameter + 30.0f;
    float ox = ((float)getWidth() - size) * 0.5f, oy = ((float)getHeight() - size) * 0.5f;
    g.drawImage(img, juce::Rectangle<float>(ox, oy, size, size));
    /* the pointer, as on the JP: white on the skirt's top, black on the cap (a little worn on some) */
    float c = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f, R = diameter * 0.5f, Rc = R * 0.62f;
    float a = (-0.75f + 1.5f * norm()) * PI;
    float sx = std::sin(a), syy = -std::cos(a);
    g.setColour(Colour(0xff151618));
    g.drawLine(c + sx * Rc * 0.18f, cy + syy * Rc * 0.18f, c + sx * Rc * 0.9f, cy + syy * Rc * 0.9f, 2.6f);
    g.setColour(Colour(0x60000000));
    g.drawLine(c + sx * R * 0.66f + 0.5f, cy + syy * R * 0.66f + 0.7f, c + sx * R * 0.97f + 0.5f, cy + syy * R * 0.97f + 0.7f, 3.4f);
    g.setColour(Colour(0xfff2f1ec).withAlpha((seed % 5u) == 0 ? 0.8f : 0.97f));
    g.drawLine(c + sx * R * 0.66f, cy + syy * R * 0.66f, c + sx * R * 0.97f, cy + syy * R * 0.97f, 2.8f);
}
void Knob::mouseDown(const juce::MouseEvent &e)
{
    if (index() < 0) return;
    if (hostMenu(e)) return;
    startV = norm(); begin();
}
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (index() < 0 || menuClick) return;
    auto k = jp_param_info(index())->kind;
    float range = e.mods.isShiftDown() ? 1400.0f : (k == PK_CHOICE ? 220.0f : 300.0f);
    setNorm(startV + (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / range);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (index() >= 0 && !menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) resetToDefault(); }
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    int i = index();
    if (i < 0 || w.deltaY == 0.0f) return;
    float m = jp_param_max(i);
    auto k = jp_param_info(i)->kind;
    float step = (k == PK_CHOICE || k == PK_SWITCH) ? 1.0f / juce::jmax(1.0f, m) : 1.0f / 127.0f;
    begin(); setNorm(norm() + ((swtd::wheelSteps(this, w) * step)) * ((k != PK_CHOICE && std::abs(w.deltaY) > 0.3f) ? 3.0f : 1.0f)); end();
}

/* ---------------------------------------------------------------------------- the VALUE dial --- */
void DataKnob::paint(juce::Graphics &g)
{
    float sc = physScale(g);
    auto img = jp_art::jpKnob(diameter, 0xDA7Au, sc);
    float size = diameter + 30.0f;
    float ox = ((float)getWidth() - size) * 0.5f, oy = ((float)getHeight() - size) * 0.5f;
    g.drawImage(img, juce::Rectangle<float>(ox, oy, size, size));
    float c = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f, R = diameter * 0.5f;
    /* (an encoder: a finger dimple in the cap, not a pointer) */
    float dx = std::sin(angle) * R * 0.38f, dy = -std::cos(angle) * R * 0.38f;
    g.setColour(Colour(0x70000000)); g.fillEllipse(c + dx - 6.0f, cy + dy - 6.0f, 12.0f, 12.0f);
    g.setColour(Colour(0x50ffffff)); g.drawEllipse(c + dx - 6.0f, cy + dy - 5.2f, 12.0f, 12.0f, 0.8f);
}
void DataKnob::step(int d, bool fine)
{
    angle += (float)d * 0.22f;
    repaint();
    shell.valueStep(d, fine);
}
void DataKnob::mouseDown(const juce::MouseEvent &e) { acc = 0; lastY = (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()); }
void DataKnob::mouseDrag(const juce::MouseEvent &e)
{
    float y = (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
    acc += y - lastY; lastY = y;
    const float det = e.mods.isShiftDown() ? 30.0f : 10.0f;
    while (acc >= det) { acc -= det; step(1, e.mods.isShiftDown()); }
    while (acc <= -det) { acc += det; step(-1, e.mods.isShiftDown()); }
}
void DataKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { if (w.deltaY != 0) step(swtd::wheelSteps(this, w), false); }

/* ----------------------------------------------------------------------------------- button --- */
void Button::paint(juce::Graphics &g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    float l = lit ? lit() : 0.0f;
    shown = l;
    jp_art::jpKey(g, { c.x - KW * 0.5f, c.y + KEY_DY - KH * 0.5f, KW, KH }, down, seed, jp_theme::KEY_TOP, jp_theme::KEY_BOTTOM);
    jp_art::led(g, { c.x, c.y + LED_DY }, 5.5f, jp_theme::LED, l);
}
bool Button::refresh()
{
    float l = lit ? lit() : 0.0f;
    if (std::abs(l - shown) < 0.01f) return false;
    repaint();
    return true;
}
void Button::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) {
        if (param) if (auto *sh = findParentComponentOfClass<Shell>()) sh->showHostMenu(param());
        return;
    }
    down = true; repaint();
    if (onPress) onPress();
}
void Button::mouseUp(const juce::MouseEvent &) { down = false; repaint(); }

/* ---------------------------------------------------------------------------------- LED list --- */
void LedList::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(value());
    auto f = Fonts::get().print(PRINT);
    g.setFont(f);
    for (int i = 0; i < names.size(); i++) {
        float y = PAD + rowH * 0.5f + rowH * (float)i;
        /* (the LED well inside: its glow is never cut off at the list's edge) */
        jp_art::led(g, { 18.0f, y }, 5.0f, jp_theme::LED, i == sel ? 1.0f : 0.0f, 18.0f);
        auto r = juce::Rectangle<float>(34.0f, y - rowH * 0.5f, (float)getWidth() - 34.0f, rowH);
        g.setColour(Colour(0x30000000)); g.drawText(names[i], r.translated(0.6f, 0.8f), juce::Justification::centredLeft, false);
        g.setColour(jp_theme::PRINT.withAlpha(i == sel ? 1.0f : 0.82f)); g.drawText(names[i], r, juce::Justification::centredLeft, false);
    }
}
void LedList::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int i = juce::jlimit(0, names.size() - 1, (int)((e.position.y - PAD) / rowH));
    begin(); setValue((float)i); end();
    repaint();
}

/* -------------------------------------------------------------------------------------- LCD --- */
static juce::String fit(juce::String a, juce::String b)
{
    /* a left, b right, twenty characters */
    a = a.substring(0, Vfd::COLS);
    int room = Vfd::COLS - a.length();
    if (b.length() >= room) b = b.substring(0, juce::jmax(0, room - 1));
    return a + juce::String::repeatedString(" ", juce::jmax(0, room - b.length())) + b;
}

bool Vfd::refresh()
{
    auto &sh = shell;
    auto &P = sh.proc;
    sh.watch();
    juce::uint32 now = juce::Time::getMillisecondCounter();
    juce::String a, b;
    if (sh.message.isNotEmpty() && now - sh.messageAt < 1900) { a = sh.message; b = sh.message2; }
    else if (sh.lastTouched >= 0 && now - sh.touchedAt < 2600) {
        int p = sh.lastTouched;
        a = fit(jp_param_info(p)->display, "");
        b = fit(sh.context(p), jpValueText(p, P.value(p)));
    } else {
        int prog = P.currentPatch();
        juce::String name = P.getProgramName(prog).substring(0, 16);
        if (P.edited()) name += "*";
        a = fit(sh.programNumber(prog), name);
        juce::String cat = prog < JP_NPRESETS ? juce::String(JP_PRESETS[prog].category) : "USER";
        juce::String right = P.comparing ? "COMPARE" : P.arpStep.load() >= 0 ? "ARP " + juce::String(P.arpStep.load() + 1) : juce::String();
        b = fit(cat, right);
    }
    lines[0] = a.paddedRight(' ', COLS).substring(0, COLS);
    lines[1] = b.paddedRight(' ', COLS).substring(0, COLS);
    if (lines[0] == shownLines[0] && lines[1] == shownLines[1]) return false;
    shownLines[0] = lines[0]; shownLines[1] = lines[1];
    repaint();
    return true;
}

void Vfd::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    /* behind the smoked glass: dark; the dots glow */
    g.setColour(jp_theme::VFD_BG); g.fillRect(r);
    const float padX = r.getWidth() * 0.035f, padY = r.getHeight() * 0.13f;
    const float cw = (r.getWidth() - 2 * padX) / (float)COLS;          /* a character: 5 dots and a gap */
    const float dw = cw / 6.0f, lh = (r.getHeight() - 2 * padY) / 2.0f, dh = lh / 9.0f;
    for (int row = 0; row < 2; row++)
        for (int col = 0; col < COLS; col++) {
            juce::juce_wchar ch = col < shownLines[row].length() ? shownLines[row][col] : (juce::juce_wchar)' ';
            if (ch < 32 || ch > 126) ch = '?';
            const uint8_t *bits = F57[ch - 32];
            float x0 = r.getX() + padX + (float)col * cw, y0 = r.getY() + padY + (float)row * lh + dh * 0.5f;
            for (int cx = 0; cx < 5; cx++)
                for (int cy = 0; cy < 8; cy++) {
                    bool lit = (bits[cx] >> cy) & 1;
                    float x = x0 + (float)cx * dw, y = y0 + (float)cy * dh;
                    if (!lit) { if (cy < 7) { g.setColour(jp_theme::VFD_OFF); g.fillRect(x + dw * 0.15f, y + dh * 0.15f, dw * 0.7f, dh * 0.7f); } continue; }
                    g.setColour(jp_theme::VFD_GLOW); g.fillEllipse(x - dw * 0.35f, y - dh * 0.35f, dw * 1.7f, dh * 1.7f);
                    g.setColour(jp_theme::VFD_ON); g.fillRoundedRectangle(x + dw * 0.1f, y + dh * 0.1f, dw * 0.8f, dh * 0.8f, dw * 0.2f);
                }
        }
    jp_art::vfdGlass(g, r);
    jp_art::glassScratch(g, { r.getX() + r.getWidth() * 0.12f, r.getBottom() - 5 }, { r.getX() + r.getWidth() * 0.27f, r.getY() + 9 }, 0.4f, 0x5A11u);
}

void Vfd::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    shell.choosePatch(this);
}
void Vfd::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0) return;
    shell.stepPatch((-swtd::wheelSteps(this, w)));
}

/* ------------------------------------------------------------------------------------ shell --- */
Shell::Shell(JpProcessor &p)
    : proc(p), palette(*this), panel(*this),
      zoom(*this, panel, PanelView::W, PanelView::H, jp_theme::TITLE, jp_theme::TITLE, &panel.sharp)
{
    addChildComponent(palette);
    addAndMakeVisible(panel);
    palette.layout(panel.width(), panel.height());
    palette.setVisible(paletteOpen());
    panel.setVisible(!paletteOpen());
    zoom.setPanelSize(panel.width(), panel.height());
    refreshZoom();
    setSize(layoutW(), layoutH());
    zoom.resized();
    startTimerHz(30);
}

void Shell::setPalette(bool open)
{
    zoom.zoomTo(-1);
    proc.uiPalette.store(open ? 1 : 0);
    palette.setVisible(open);
    panel.setVisible(!open);
    resized();
    if (onLayout) onLayout();
}

void Shell::resized()
{
    panel.setBounds(0, 0, (int)panel.width(), (int)panel.height());
    palette.setBounds(0, 0, (int)panel.width(), (int)panel.height());
    zoom.resized();
}
void Shell::refreshZoom() { zoom.setSections(swtd::HelpSettings::zoom() ? panel.zoomSections() : std::vector<szoom::Section>()); }

Shell::~Shell() { stopTimer(); }

void Shell::touched(int i)
{
    lastTouched = i; touchedAt = juce::Time::getMillisecondCounter();
    message.clear();
}

/* a parameter that moved by itself since the last look - a hardware knob, MIDI learn, automation -
 * lands in the display like a turned knob; many at once is a patch change and is left alone */
void Shell::watch()
{
    if (seen.size() != (size_t)JP_NPARAM) {
        seen.resize((size_t)JP_NPARAM);
        for (int i = 0; i < JP_NPARAM; i++) seen[(size_t)i] = proc.value(i);
        return;
    }
    int moved = -1, count = 0;
    for (int i = 0; i < JP_NPARAM; i++) {
        float v = proc.value(i);
        if (v != seen[(size_t)i]) { seen[(size_t)i] = v; moved = i; count++; }
    }
    if (count >= 1 && count <= 3) touched(moved);
}

/* the second line: what a knob does with the wave chosen, or where it belongs */
juce::String Shell::context(int i) const
{
    static const char *const C1[NW1][2] = { { "detune", "mix" }, { "offset", "offset lfo1" }, { "colour", "resonance" },
                                            { "harmonics", "feedback" }, { "width", "PWM lfo1" }, { "shape", "shape lfo1" },
                                            { "fold", "fold lfo1" } };
    static const char *const C2[NW2][2] = { { "width", "PWM lfo1" }, { "shape", "shape lfo1" }, { "fold", "fold lfo1" }, { "colour", "resonance" } };
    if (i == P_O1_C1 || i == P_O1_C2) return C1[juce::jlimit(0, NW1 - 1, (int)std::lround(proc.value(P_O1_WAVE)))][i == P_O1_C2];
    if (i == P_O2_C1 || i == P_O2_C2) return C2[juce::jlimit(0, NW2 - 1, (int)std::lround(proc.value(P_O2_WAVE)))][i == P_O2_C2];
    if (i == P_ARP_TEMPO && proc.value(P_ARP_SYNC) > 0.5f && proc.hostBpm > 0) return "host " + juce::String((int)std::lround(proc.hostBpm));
    if (i == P_DLY_TIME && proc.value(P_DLY_SYNC) > 0.5f) return "synced";
    if (i == P_L1_RATE && proc.value(P_L1_SYNC) > 0.5f) return "synced";
    if (i <= P_O1_C2) return "osc 1";
    if (i <= P_O2_C2) return "osc 2";
    if (i <= P_SHIFT) return "common";
    if (i <= P_F_VEL) return "filter";
    if (i <= P_A_VEL) return "amp";
    if (i <= P_L1_SYNC) return "lfo 1";
    if (i <= P_L2_AMP) return "lfo 2";
    if (i <= P_AT_CUT) return "voice";
    if (i <= P_MFX_LEVEL) return "effects";
    if (i <= P_DLY_LEVEL) return "delay";
    if (i <= P_ARP_SYNC) return "arpeggio";
    return "system";
}

void Shell::showHostMenu(int i)
{
    if (i < 0) return;
    swtd::MidiLearn::showMenuFor(*this, proc.param(i));   /* MIDI Learn / Forget MIDI, then the host's menu */
}

juce::String Shell::programNumber(int prog) const
{
    if (prog < JP_NPRESETS) return "P" + juce::String(prog).paddedLeft('0', 2);
    return "U" + juce::String(prog - JP_NPRESETS + 1).paddedLeft('0', 2);
}

void Shell::choosePatch(juce::Component *near)
{
    juce::PopupMenu m;
    juce::StringArray cats;
    for (int i = 0; i < JP_NPRESETS; i++) cats.addIfNotAlreadyThere(JP_PRESETS[i].category);
    int cur = proc.currentPatch();
    for (auto &c : cats) {
        juce::PopupMenu sub;
        for (int i = 0; i < JP_NPRESETS; i++)
            if (c == JP_PRESETS[i].category) sub.addItem(i + 1, programNumber(i) + "  " + JP_PRESETS[i].name, true, i == cur);
        m.addSubMenu(c, sub, true, nullptr, cur < JP_NPRESETS && c == JP_PRESETS[cur].category);
    }
    if (!proc.userPresets.empty()) {
        juce::PopupMenu sub;
        swtd::presets::addGrouped(sub, proc.userCategories, cur - JP_NPRESETS, [&](juce::PopupMenu &t, int i) {
            t.addItem(JP_NPRESETS + i + 1, programNumber(JP_NPRESETS + i) + "  " + proc.userPresets[(size_t)i].name, true, JP_NPRESETS + i == cur);
        });
        m.addSubMenu("USER", sub, true, nullptr, cur >= JP_NPRESETS);
    }
    m.addSeparator();
    m.addItem(900001, "Open patch folder");
    m.addItem(900002, "Import patchs... (.jp8888 files or a .zip)");
    m.addSeparator();
    m.addItem(900000, "MPE (each note its own bend, pressure, slide)", true, proc.mpeOn.load());
    juce::Component::SafePointer<Shell> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(near), [self](int r) {
        if (self == nullptr || r <= 0) return;
        if (r == 900000) { self->proc.mpeOn = !self->proc.mpeOn.load(); return; }
        if (r == 900001) { pfio::open(self->proc.presetFolder()); return; }
        if (r == 900002) {
            auto *pr = &self->proc;
            pfio::choose(*self, pr->presetFolder(), ".jp8888", "patch", [pr] { pr->loadUserPresets(); });
            return;
        }
        self->proc.loadPatch(r - 1);
        self->lastTouched = -1;
    });
}

void Shell::stepPatch(int d)
{
    int n = proc.numPatches();
    proc.loadPatch(((proc.currentPatch() + d) % n + n) % n);
    lastTouched = -1;
    message.clear();
}

void Shell::startWrite()
{
    if (!nameEntry) {
        nameEntry = std::make_unique<juce::TextEditor>();
        nameEntry->setFont(Fonts::get().text(44.0f));
        nameEntry->setColour(juce::TextEditor::backgroundColourId, Colour(0xf00d141c));
        nameEntry->setColour(juce::TextEditor::outlineColourId, Colour(0xff3a4a5f));
        nameEntry->setColour(juce::TextEditor::focusedOutlineColourId, jp_theme::VFD_ON);
        nameEntry->setColour(juce::TextEditor::textColourId, Colour(0xffeef2f6));
        nameEntry->setInputRestrictions(16);
        nameEntry->setTextToShowWhenEmpty("patch name  (enter: write)", Colour(0xff7d8a9c));
        nameEntry->setJustification(juce::Justification::centredLeft);
        addChildComponent(*nameEntry);
        nameEntry->onReturnKey = [this] {
            auto name = nameEntry->getText();
            nameEntry->setVisible(false);
            int r = proc.savePreset(name);
            say(r >= 0 ? fit("Patch written", "") : fit("Not written", ""), r >= 0 ? fit(name.trim(), programNumber(r)) : juce::String());
        };
        nameEntry->onEscapeKey = [this] { nameEntry->setVisible(false); };
        nameEntry->onFocusLost = [this] { nameEntry->setVisible(false); };
    }
    juce::Component &disp = paletteOpen() ? (juce::Component &)palette.vfd : (juce::Component &)panel.vfd;
    auto b = getLocalArea(&disp, disp.getLocalBounds());
    nameEntry->setBounds(juce::Rectangle<int>(b.getX(), b.getBottom() + 14, juce::jmax(b.getWidth(), 520), 76).constrainedWithin(getLocalBounds()));
    juce::String nm = proc.getProgramName(proc.currentPatch());
    nameEntry->setText(nm == "Init Patch" ? "" : nm, false);
    nameEntry->setVisible(true);
    nameEntry->toFront(true);
    nameEntry->grabKeyboardFocus();
    nameEntry->selectAll();
}

/* the VALUE dial: the parameter touched last (while the LCD shows it), else the patch */
void Shell::valueStep(int d, bool fine)
{
    juce::uint32 now = juce::Time::getMillisecondCounter();
    int p = lastTouched;
    if (p < 0 || now - touchedAt > 6000) { stepPatch(d); return; }
    auto k = jp_param_info(p)->kind;
    float v = proc.value(p);
    if (k == PK_CHOICE || k == PK_SWITCH) v += (float)d;
    else v += (float)d / 127.0f * (fine ? 0.25f : 1.0f);
    auto *par = proc.param(p);
    swtd::gestureBegin(par);
    proc.setValue(p, v);
    swtd::gestureEnd(par);
    touched(p);
}

void Shell::timerCallback() { if (palette.isVisible()) palette.tick(); else panel.tick(); }

/* ----------------------------------------------------------------------------------- editor --- */
JpEditor::JpEditor(JpProcessor &p) : AudioProcessorEditor(&p), proc(p), shell(p)
{
    tips.setFinder([this](juce::Component &c, juce::Point<int>) -> swtd::Found {
        swtd::Found f;
        if (auto *k = dynamic_cast<jp_ui::Control *>(&c)) { int i = k->index(); if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); f.label = k->label; }
        return f;
    });
    addAndMakeVisible(shell);
    setResizable(true, true);
    shell.onLayout = [this] { fitLayout(); };
    fitLayout();
    help.withManual(kManual, juce::String::fromUTF8("YR-1998"));
    addAndMakeVisible(help);
    help.withZoom();
    help.onChange = [this] { shell.refreshZoom(); };
    placeHelp();
    if (welcome::pending("YR-1998")) {
        welcome::Card::Info wi;
        wi.plugin = "YR-1998";
        wi.title = "YR-1998";
        wi.glow = jp_theme::LED;
        for (int i = 1; i < JP_NPRESETS && i <= 3; i++)
            { juce::String n(JP_PRESETS[i].name); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<JpEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on, HiDPI included */
}

/* the window at the scale kept for it (never larger than the screen) */
void JpEditor::fitLayout()
{
    const float W = (float)shell.layoutW(), H = (float)shell.layoutH();
    const bool first = proc.uiScale.load() <= 0.0f;      /* (never set: 100 % and 70 % of the screen at most) */
    float s = first ? 1.0f : juce::jlimit(0.25f, 1.2f, proc.uiScale.load());
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        s = juce::jmin(s, (float)d->userArea.getHeight() * (first ? 0.7f : 0.9f) / H, (float)d->userArea.getWidth() * (first ? 0.7f : 0.95f) / W);
    s = juce::jmax(0.25f, s);
    ready = false;
    getConstrainer()->setFixedAspectRatio((double)W / H);
    setResizeLimits((int)(W * 0.25f), (int)(H * 0.25f), (int)(W * 1.2f), (int)(H * 1.2f));
    ready = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    resized();
}

JpEditor::~JpEditor() { JpProcessor::rememberUi(proc.uiScale.load(), proc.uiPalette.load()); }

/* the "?": right beside the PHONE button, the same place in every plugin */
void JpEditor::placeHelp()
{   /* ? + Ko-fi centred between PHONE and the badge */
    auto p = jp_ui::PanelView::phoneArea(); const float W = (float)shell.layoutW(), H = (float)shell.layoutH(), d = p.getHeight();
    help.place((p.getRight() + juce::jmax(6.0f, d * 0.3f) + d * 0.5f + 17.0f * W / 2347.0f) / W, p.getCentreY() / H, d / W);
}

void JpEditor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    placeHelp();
    float s = (float)getWidth() / (float)shell.layoutW();
    shell.setTransform(juce::AffineTransform::scale(s));
    if (ready) proc.uiScale.store(s);
}
