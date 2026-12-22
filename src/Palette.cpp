/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The fader page (as on JD-NEIN, SCHULTZ and SUPERLOVA): FADERS swaps the panel for it, at the same size, PANEL swaps
 * back. Every parameter straight to hand - faders for values (drag, Shift: fine, double-click: its default, the wheel),
 * LEDs for a few choices (a click), small LCD windows for long lists (a click: the list; the wheel: the next).
 * Right-click: the host's menu. The sections flow into as many rows as the width needs, each row spread to fill it. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "Art.h"
#include "Parts.h"
#include "Theme.h"
#include <cmath>

using namespace jp_ui;
using juce::Colour;

namespace {
/* the panel's colours (Theme.h) */
const Colour C_COAT = jp_theme::BODY, C_INK = jp_theme::PRINT, C_LED = jp_theme::LED;
constexpr float FW = 70.0f, LW = 118.0f, SW = 160.0f;   /* a fader's column, an LED list's, a window's */
constexpr float EAR = 78.0f, UTOP = 0.0f, HEADH = 150.0f, BOTTOM = 26.0f, SIDE = EAR + 10.0f;
juce::uint32 hashOf(const juce::String &s, int x, int y) { return (juce::uint32)s.hashCode() * 2654435761u ^ (juce::uint32)(x * 73856093 ^ y * 19349663); }
}

/* --------------------------------------------------------------------------------- controls --- */
void PFader::paint(juce::Graphics &g)
{
    auto t = track();
    float y = t.getBottom() - norm() * t.getHeight();
    jp_parts::cap(g, { t.getCentreX(), y }, hashOf(label, getX(), getY()), capScale);
}
void PFader::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = norm(); begin(); }
void PFader::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick) return;
    float sens = track().getHeight() * (e.mods.isShiftDown() ? 5.0f : 1.0f);
    setNorm(startV - (float)e.getDistanceFromDragStartY() / sens);
}
void PFader::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void PFader::mouseDoubleClick(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) resetToDefault(); }
void PFader::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    int i = index();
    auto k = jp_param_info(i)->kind;
    float step = (k == PK_CHOICE || k == PK_SWITCH) ? 1.0f / juce::jmax(1.0f, jp_param_max(i)) : 1.0f / 127.0f;
    begin(); setNorm(norm() + ((swtd::wheelSteps(this, w) * step))); end();
}

void PLeds::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(value());
    g.setFont(Fonts::get().print(18.5f));
    for (int i = 0; i < names.size(); i++) {
        float y = PAD + ROW * 0.5f + ROW * (float)i;
        jp_parts::led(g, { 14.0f, y }, 4.6f, i == sel ? 1.0f : 0.0f, 14.0f);
        g.setColour(i == sel ? C_INK : C_INK.withAlpha(0.7f));
        g.drawText(names[i], juce::Rectangle<float>(27.0f, y - ROW * 0.5f, (float)getWidth() - 27.0f, ROW), juce::Justification::centredLeft);
    }
}
void PLeds::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int i = juce::jlimit(0, names.size() - 1, (int)((e.position.y - PAD) / ROW));
    begin(); setValue((float)i); end();
    repaint();
}

void PSelect::paint(juce::Graphics &g)
{
    /* a small LCD window, set into the lacquer (its bezel black, a hair of light along its lower edge) */
    auto r = getLocalBounds().toFloat().reduced(3.0f);
    g.setColour(Colour(0x55000000)); g.fillRoundedRectangle(r.expanded(2.5f).translated(0, -0.8f), 4.0f);
    g.setColour(Colour(0x40fffff0)); g.drawLine(r.getX() + 3, r.getBottom() + 2.6f, r.getRight() - 3, r.getBottom() + 2.6f, 0.8f);
    g.setColour(Colour(0xff050507)); g.fillRoundedRectangle(r, 3.0f);
    auto in = r.reduced(3.0f);
    g.setColour(jp_theme::VFD_BG); g.fillRoundedRectangle(in, 2.0f);
    juce::String t = index() >= 0 ? jpValueText(index(), value()) : juce::String();
    g.setFont(Fonts::get().text(21.0f));
    g.setColour(jp_theme::VFD_GLOW); g.drawFittedText(t, in.reduced(8, 0).toNearestInt().translated(0, 1), juce::Justification::centredLeft, 1, 0.7f);
    g.setColour(jp_theme::WIN_TEXT); g.drawFittedText(t, in.reduced(8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    juce::Path p; float x = in.getRight() - 10, y = in.getCentreY();
    p.addTriangle(x - 4, y - 2, x + 4, y - 2, x, y + 3);
    g.setColour(jp_theme::WIN_TEXT.withAlpha(0.6f)); g.fillPath(p);
    jp_parts::draw(g, "glass", in, 0.25f);
}
void PSelect::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    juce::PopupMenu m;
    int p = index();
    auto *d = jp_param_info(p);
    int cur = (int)std::lround(value());
    for (int i = 0; i < d->count; i++) m.addItem(i + 1, jpValueText(p, (float)i), true, i == cur);
    juce::Component::SafePointer<PSelect> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self](int r) {
        if (r <= 0 || !self) return;
        self->begin(); self->setValue((float)(r - 1)); self->end();
        self->repaint();
    });
}
void PSelect::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    int d = (-swtd::wheelSteps(this, w));
    begin(); setValue(value() + (float)d); end();
    repaint();
}

/* ----------------------------------------------------------------------------------- layout --- */
Palette::Palette(Shell &s) : vfd(s), back("panel"), shell(s)
{
    addAndMakeVisible(vfd);
    back.onPress = [&s] { s.setPalette(false); };
    back.lit = [] { return 0.0f; };
    addAndMakeVisible(back);
}

void Palette::layout(float width, float height)
{
    ctrls.clear(); bands.clear(); labels.clear(); slots.clear();
    bg = {}; bgScale = 0;
    w = width; h = height;
    /* the head: the name, the LCD (the same as the panel's: click for the patches, the wheel steps), PANEL */
    head = { SIDE, 22.0f, w - 2 * SIDE, HEADH - 22.0f };
    {
        const float vw = 400.0f, vh = 96.0f;
        vfd.setBounds((int)std::lround(head.getCentreX() - vw * 0.5f), (int)std::lround(head.getCentreY() - vh * 0.5f), (int)vw, (int)vh);
        float bx = head.getRight() - 80.0f, by = head.getCentreY() - 14.0f;
        back.setBounds((int)(bx - 50), (int)(by - 50), 100, 100);
    }
    struct Col { int kind; int p; juce::String l; juce::StringArray names; int p2 = -1; juce::String l2;
                 float colW() const { return kind == 0 ? FW : kind == 1 ? (names.size() <= 2 ? 88.0f : LW) : SW; } };
    auto F = [](int p, const char *l) { return Col{ 0, p, l, {} }; };
    auto L = [](int p, const char *l, juce::StringArray n) { return Col{ 1, p, l, std::move(n) }; };
    auto Sl = [](int p, const char *l, int p2 = -1, const char *l2 = "") { return Col{ 2, p, l, {}, p2, l2 }; };
    struct Sec { juce::String title; std::vector<Col> cols; float width() const {
        float x = 14.0f; for (auto &c : cols) x += c.colW(); return x; } };
    const juce::StringArray OFFON{ "off", "on" };
    std::vector<Sec> secs = {
        { "OSC 1", { L(P_O1_WAVE, "wave", { "super saw", "tri mod", "noise", "feedback", "square", "saw", "triangle" }), F(P_O1_C1, "ctrl 1"), F(P_O1_C2, "ctrl 2") } },
        { "OSC 2", { L(P_O2_WAVE, "wave", { "square", "saw", "triangle", "noise" }), F(P_O2_RANGE, "range"), F(P_O2_FINE, "fine"), F(P_O2_C1, "ctrl 1"),
                     F(P_O2_C2, "ctrl 2"), L(P_O2_SYNC, "sync", OFFON) } },
        { "COMMON", { F(P_BALANCE, "balance"), F(P_XMOD, "x-mod"), L(P_RING, "ring", OFFON), F(P_P_LFO1, "lfo 1"), Sl(P_SHIFT, "osc shift"),
                      F(P_P_A, "p.att"), F(P_P_D, "p.dec"), F(P_P_ENV, "p.env") } },
        { "LFO 1", { L(P_L1_WAVE, "wave", { "tri", "saw", "square", "s&h" }), F(P_L1_RATE, "rate"), F(P_L1_FADE, "fade"), Sl(P_L1_SYNC, "tempo") } },
        { "LFO 2", { F(P_L2_RATE, "rate"), F(P_L2_PITCH, "pitch"), F(P_L2_FILTER, "filter"), F(P_L2_AMP, "amp") } },
        { "FILTER", { L(P_F_TYPE, "type", { "hpf", "bpf", "lpf" }), L(P_F_SLOPE, "slope", { "-12 dB", "-24 dB" }), F(P_F_CUT, "cutoff"),
                      F(P_F_RES, "reso"), F(P_F_KEY, "key"), F(P_F_LFO1, "lfo 1"), F(P_F_ENV, "env"), F(P_F_VEL, "velo"),
                      F(P_F_A, "attack"), F(P_F_D, "decay"), F(P_F_S, "sustain"), F(P_F_R, "release") } },
        { "AMP", { F(P_A_LEVEL, "level"), F(P_A_LFO1, "lfo 1"), F(P_A_VEL, "velo"), F(P_A_A, "attack"), F(P_A_D, "decay"), F(P_A_S, "sustain"),
                   F(P_A_R, "release") } },
        { "VOICE", { L(P_MONO, "mono", OFFON), L(P_LEGATO, "legato", OFFON), L(P_UNISON, "unison", OFFON), F(P_UNI_DETUNE, "detune"), F(P_VCM, "vcm"),
                     L(P_PORTA, "porta", OFFON), F(P_PORTA_TIME, "time"), Sl(P_BEND, "bend range", P_VOICES, "voices"), F(P_WHEEL_LFO, "vibrato"),
                     F(P_AT_CUT, "a.touch"), F(P_VOLUME, "volume") } },
        { "EFFECTS", { F(P_BASS, "bass"), F(P_TREBLE, "treble"), Sl(P_MFX_TYPE, "multi-fx", P_DLY_TYPE, "delay"), F(P_MFX_LEVEL, "mfx lvl"),
                       Sl(P_DLY_SYNC, "delay tempo"), F(P_DLY_TIME, "time"), F(P_DLY_FB, "fdbk"), F(P_DLY_LEVEL, "dly lvl") } },
        { "ARPEGGIO", { L(P_ARP_ON, "arp", OFFON), L(P_ARP_HOLD, "hold", OFFON), Sl(P_ARP_MODE, "mode", P_ARP_RANGE, "range"),
                        Sl(P_ARP_BEAT, "beat"), F(P_ARP_TEMPO, "tempo"), L(P_ARP_SYNC, "host sync", OFFON) } },
    };

    /* the sections into rows (each as wide as the window lets it), each row spread to fill its width */
    const float avail = w - 2 * SIDE;
    /* (as many rows as the width needs, the sections spread evenly over them - no row left half empty) */
    float total = 0;
    for (auto &sc : secs) total += sc.width();
    const int nrows = juce::jmax(1, (int)std::ceil(total / (avail * 0.94f)));   /* (a little room in each) */
    const float target = total / (float)nrows;
    std::vector<std::vector<size_t>> rows(1);
    float at = 0;
    for (size_t i = 0; i < secs.size(); i++) {
        float sw = secs[i].width();
        if (!rows.back().empty() && at + sw * 0.5f > target * (float)rows.size() && (int)rows.size() < nrows) rows.emplace_back();
        at += sw;
        rows.back().push_back(i);
    }
    float y = head.getBottom() + 12.0f;
    const float rowH = (h - BOTTOM - y) / (float)rows.size();
    const float fh = juce::jlimit(110.0f, 360.0f, rowH - 106.0f);
    for (auto &row : rows) {
        float rowW = 0;
        for (auto i : row) rowW += secs[i].width();
        float stretch = avail / rowW;
        float x = SIDE;
        for (auto i : row) {
            auto &sc = secs[i];
            float sw = sc.width() * stretch;
            bands.push_back({ { x, y, sw, rowH }, sc.title });
            float cx = x + 7.0f * stretch, cy = y + 50.0f;
            for (auto &c : sc.cols) {
                float cw = c.colW() * stretch;
                int p = c.p;
                if (c.kind == 0) {
                    auto f = std::make_unique<PFader>(shell, [p] { return p; }, c.l);
                    f->setBounds(f->boundsFor(cx + cw * 0.5f, cy + 16.0f, fh - 32.0f));
                    slots.push_back(f->track().translated((float)f->getX(), (float)f->getY()).expanded(0.0f, 6.0f));
                    labels.push_back({ { cx + cw * 0.5f, cy + fh + 32.0f }, c.l });
                    addAndMakeVisible(*f); ctrls.push_back(std::move(f));
                } else if (c.kind == 1) {
                    auto l = std::make_unique<PLeds>(shell, p, c.l, c.names);
                    l->setBounds((int)(cx + 1), (int)(cy + 28 - PLeds::PAD), (int)(cw - 8), (int)(PLeds::ROW * (float)c.names.size() + 2 * PLeds::PAD));
                    labels.push_back({ { cx + cw * 0.5f, cy + 14.0f }, c.l });
                    addAndMakeVisible(*l); ctrls.push_back(std::move(l));
                } else {
                    auto s1 = std::make_unique<PSelect>(shell, [p] { return p; }, c.l);
                    s1->setBounds((int)(cx + 6), (int)(cy + 26), (int)(cw - 14), 44);
                    labels.push_back({ { cx + cw * 0.5f, cy + 14.0f }, c.l });
                    addAndMakeVisible(*s1); ctrls.push_back(std::move(s1));
                    if (c.p2 >= 0) {
                        int p2 = c.p2;
                        auto s2 = std::make_unique<PSelect>(shell, [p2] { return p2; }, c.l2);
                        s2->setBounds((int)(cx + 6), (int)(cy + 118), (int)(cw - 14), 44);
                        labels.push_back({ { cx + cw * 0.5f, cy + 106.0f }, c.l2 });
                        addAndMakeVisible(*s2); ctrls.push_back(std::move(s2));
                    }
                }
                cx += cw;
            }
            x += sw;
        }
        y += rowH;
    }
    setSize((int)w, (int)h);
}

void Palette::paint(juce::Graphics &g)
{
    float sc = juce::jlimit(1.0f, 2.5f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f);
    if (!bg.isValid() || bgScale < sc - 0.01f) {
        /* the same blue lacquer with its flake, the lamp where it is over the panel; where hands go to the faders, a
           little polish and a fingerprint or two (never on a cap: the caps are drawn on top) */
        std::vector<juce::Rectangle<float>> wear;
        std::vector<jp_art::Print> prints;
        for (size_t k = 0; k < bands.size(); k += 3) wear.push_back(bands[k].r.reduced(bands[k].r.getWidth() * 0.3f, 60.0f));
        for (size_t k = 1; k < bands.size(); k += 4)
            prints.push_back({ { bands[k].r.getCentreX() + 30.0f, bands[k].r.getBottom() - 30.0f }, 8.5f, 0.3f * (float)k, (juce::uint32)(40 + k) });
        std::vector<jp_art::Zone> zones;
        for (auto &bd : bands) zones.push_back({ bd.r.reduced(3.0f), 9.0f, jp_theme::BOX, 1.12f });
        auto coat = jp_art::paint((int)w, (int)h, sc, C_COAT, 0x7B3u, jp_art::LAMP, wear, prints, nullptr, 0.85f, 0.3f, {}, &zones);
        bg = juce::Image(juce::Image::RGB, (int)std::lround(w * sc), (int)std::lround(h * sc), false);
        juce::Graphics b(bg);
        b.addTransform(juce::AffineTransform::scale(sc));
        b.fillAll(Colour(0xff0a0a0b));
        juce::Path unit;
        unit.addRoundedRectangle(2.0f, 2.0f, w - 4.0f, h - 6.0f, 7.0f);
        {
            juce::Graphics::ScopedSaveState ss(b);
            b.reduceClipRegion(unit);
            b.drawImage(coat, { 0, 0, w, h });
        }
        b.setColour(Colour(0x55f0f6ff)); b.drawLine(10, 3.2f, w - 10, 3.2f, 1.2f);
        b.setColour(Colour(0x90000000)); b.strokePath(unit, juce::PathStrokeType(1.6f));
        /* the rack ears: slots, a screw in two of them */
        for (int side = 0; side < 2; side++) {
            float x = side ? w - EAR * 0.5f : EAR * 0.5f;
            for (float yy : { 0.1f, 0.5f, 0.9f }) jp_parts::rackSlot(b, { x, h * yy });
        }
        jp_parts::rackScrew(b, { EAR * 0.5f - 6, h * 0.1f }, 0);
        jp_parts::rackScrew(b, { w - EAR * 0.5f + 5, h * 0.9f }, 1);
        jp_art::scratch(b, { w - 66, h * 0.9f - 20 }, 0.4f, 22, 0.2f, 0.5f, 0x53u);
        /* years of use: the lacquer chipped at a few frame corners, a scratch here and there where a cap was pushed past */
        juce::Random rnd(0x5EEDu);
        for (size_t k = 0; k < bands.size(); k++) {
            if (k % 4 == 2) jp_art::scratch(b, { bands[k].r.getX() + bands[k].r.getWidth() * (0.25f + 0.5f * rnd.nextFloat()), bands[k].r.getBottom() - 40.0f },
                                             -0.2f + 0.4f * rnd.nextFloat(), 18.0f + 30.0f * rnd.nextFloat(), 0.15f, 0.35f, (juce::uint32)(0x5C0u + k));
        }
        /* the sections: printed white lines, their names */
        for (auto &bd : bands) {
            auto r = bd.r.reduced(3.0f);
            b.setColour(jp_theme::BOX_EDGE); b.drawRoundedRectangle(r.reduced(0.6f), 9.0f, 0.8f);
            auto f = Fonts::get().heading(26.0f).withExtraKerningFactor(0.06f);
            b.setFont(f);
            b.setColour(jp_theme::TITLE); b.drawSingleLineText(bd.title, (int)(r.getX() + 18), (int)(r.getY() + 36));
        }
        /* the head: the name left, the LCD's bezel, PANEL's name */
        {
            auto r = head;
            auto hf = Fonts::get().heading(58.0f).withExtraKerningFactor(0.04f);
            b.setFont(hf);
            b.setColour(Colour(0x50000000)); b.drawSingleLineText("YR-1998", (int)(r.getX() + 14.6f), (int)(r.getCentreY() + 14.8f));
            b.setColour(jp_theme::BRAND); b.drawSingleLineText("YR-1998", (int)(r.getX() + 14), (int)(r.getCentreY() + 14));
            auto pf = Fonts::get().print(19.0f);
            b.setFont(pf);
            b.setColour(C_INK.withAlpha(0.85f));
            b.drawSingleLineText("fader page", (int)(r.getX() + 300), (int)(r.getCentreY() + 10));
            auto vb = vfd.getBounds().toFloat();
            jp_parts::bezel(b, vb);
            auto c = back.getBounds().toFloat().getCentre();
            float tw = juce::GlyphArrangement::getStringWidth(pf, back.name);
            b.setColour(C_INK); b.drawSingleLineText(back.name, (int)std::lround(c.x - tw * 0.5f), (int)std::lround(c.y + Button::KEY_DY + Button::KH * 0.5f + 30.0f));
        }
        /* each fader's slot: cut into the lacquer, its scale printed beside it, rubbed thin where the thumbs go */
        for (size_t k = 0; k < slots.size(); k++) {
            auto s = slots[k];
            jp_parts::slot(b, s.withSizeKeepingCentre(9.0f, s.getHeight()));
            const float worn = 0.55f + 0.45f * rnd.nextFloat();
            for (int q = 0; q <= 10; q++) {
                float yy = s.getY() + 6.0f + (s.getHeight() - 12.0f) * (float)q / 10.0f;
                float len = (q % 5 == 0) ? 10.0f : 6.0f;
                float a = (q >= 3 && q <= 7) ? worn * (0.75f + 0.25f * rnd.nextFloat()) : 0.9f + 0.1f * rnd.nextFloat();
                b.setColour(Colour(0x30000000).withMultipliedAlpha(a)); b.drawLine(s.getX() - 9.0f - len + 0.4f, yy + 0.6f, s.getX() - 9.0f + 0.4f, yy + 0.6f, 1.4f);
                b.setColour(C_INK.withAlpha(a * 0.9f)); b.drawLine(s.getX() - 9.0f - len, yy, s.getX() - 9.0f, yy, (q % 5 == 0) ? 1.8f : 1.2f);
            }
            if (k % 5 == 3) {
                float yy = s.getY() + s.getHeight() * (0.3f + 0.4f * rnd.nextFloat());
                b.setColour(Colour(0x16ffffff)); b.drawLine(s.getRight() + 5.0f, yy, s.getRight() + 13.0f, yy + 2.0f, 0.8f);
                b.setColour(Colour(0x12000000)); b.drawLine(s.getRight() + 5.0f, yy + 0.8f, s.getRight() + 13.0f, yy + 2.8f, 0.6f);
            }
            (void)k;
        }
        /* the print */
        auto f = Fonts::get().print(19.5f);
        b.setFont(f);
        for (auto &l : labels) {
            float tw = juce::GlyphArrangement::getStringWidth(f, l.s);
            b.setColour(Colour(0x40000000)); b.drawSingleLineText(l.s, (int)std::lround(l.at.x - tw * 0.5f + 0.6f), (int)std::lround(l.at.y + 0.8f));
            b.setColour(C_INK); b.drawSingleLineText(l.s, (int)std::lround(l.at.x - tw * 0.5f), (int)std::lround(l.at.y));
        }
        std::vector<juce::Rectangle<float>> feet;
        for (auto &q : slots) feet.push_back(q.expanded(8.0f, 0.0f));
        for (auto &bd : bands) feet.push_back(bd.r.reduced(12.0f));
        jp_parts::dust(b, { 0, 0, w, h }, feet, 0xD057u);
        bgScale = sc;
    }
    g.drawImage(bg, { 0, 0, w, h });
}

void Palette::paintOverChildren(juce::Graphics &g) { jp_art::roomLight(g, { 0, 0, w, h }, jp_art::LAMP); }

void Palette::tick()
{
    vfd.refresh();
    back.refresh();
    for (auto &c : ctrls) if (c->changed()) c->repaint();
}
