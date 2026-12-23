/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The panel: laid out as the JP-8080's rack front - the sections as dark boxes on the lacquered body (flake in the
 * coat, its fine peel lit by a lamp over the top right), titles and print in the colours of Theme.h. The coat, the
 * boxes, the print, the knobs' scales, the fader slots and the rack ears are one picture (drawn again only when the
 * window grows; under a section zoom the section is drawn again on its own, sharp); the knobs, faders, keys, LEDs and
 * the display are drawn as they change. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include "Parts.h"
#include "Theme.h"
#include <cmath>
#include <algorithm>
#include "../common/SwtdPicture.h"

using namespace jp_ui;
using juce::Colour;
using namespace jp_theme;

namespace {
constexpr float PI = 3.14159265f;
constexpr float EAR = 78.0f, X0 = EAR + 10.0f, X1 = PanelView::W - EAR - 10.0f, G = 10.0f;
constexpr float R1 = 24.0f, H1 = 262.0f, R2 = R1 + H1 + G, H2 = 420.0f, R3 = R2 + H2 + G, H3 = 440.0f, R4 = R3 + H3 + G, H4 = 300.0f;
constexpr float KD = 80.0f;                      /* the knobs (big, as on the JP) */
constexpr float LS = 22.5f;                      /* the print under the knobs, faders and keys */
juce::Image *coatImg = nullptr;
float coatScale = 0;
} // namespace

void jp_ui::releasePanelImages() { delete coatImg; coatImg = nullptr; coatScale = 0; }

PanelView::PanelView(Shell &s) : vfd(s), shell(s)
{
    setSize((int)W, (int)H);
    build();
    tag = swtd::soft(juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize));
}
/* the print's font: a size up, readable on a 1080p screen (the window at ~67 %); a centred name no wider than the room
   to its neighbours on its line and to its section's box (squeezed a little, never into them) */
juce::Font PanelView::panelPrint(const Text &t) const
{
    auto &F = Fonts::get();
    auto font = (t.bold ? F.heading(t.size) : F.print(t.size * 1.2f)).withExtraKerningFactor(t.kern);
    if (t.bold || t.just != 1) return font;
    float room = 1.0e6f;
    for (auto &o : texts)
        if (&o != &t && o.just == 1 && !o.bold && std::abs(o.at.y - t.at.y) < 4.0f && std::abs(o.at.x - t.at.x) > 1.0f)
            room = std::min(room, std::abs(o.at.x - t.at.x) - 8.0f);
    const juce::Rectangle<float> *in = nullptr;
    for (auto &fr : frames)
        if (fr.kind == 0 && fr.r.contains(t.at) && (in == nullptr || fr.r.getWidth() < in->getWidth())) in = &fr.r;
    if (in != nullptr) room = std::min(room, 2.0f * std::min(t.at.x - in->getX(), in->getRight() - t.at.x) - 8.0f);
    const float w = juce::GlyphArrangement::getStringWidth(font, t.s);
    if (w > room && room > 10.0f) font = font.withHorizontalScale(juce::jmax(0.65f, room / w));
    return font;
}

PanelView::~PanelView()
{
    abortUpgrade.store(true);
    if (upgrader.joinable()) upgrader.join();
    delete upgraded.exchange(nullptr);
}

Knob *PanelView::knob(std::function<int()> t, const juce::String &label, float x, float y, float d, bool centreDot, int steps)
{
    auto *k = new Knob(shell, std::move(t), label, d);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    int size = (int)std::lround(d * jp_parts::KNOB_PIC);
    place(k, { (int)std::lround(x - (float)size * 0.5f), (int)std::lround(y - (float)size * 0.5f), size, size });
    dots.push_back({ { x, y }, d * 0.5f + 5.0f, steps, centreDot });
    /* (as on the JP: the name above the knob; a bipolar one's ends marked - and +) */
    if (label.isNotEmpty()) text(x, y - d * 0.5f - 25.0f, label, LS, PRINT);
    if (centreDot) {
        float r = d * 0.5f + 28.0f;
        text(x - std::sin(0.75f * PI) * r - 2.0f, y + std::cos(0.75f * PI) * -r + 8.0f, "-", 20.0f, PRINT, 1, true);
        text(x + std::sin(0.75f * PI) * r + 2.0f, y + std::cos(0.75f * PI) * -r + 8.0f, "+", 20.0f, PRINT, 1, true);
    }
    return k;
}

Button *PanelView::button(const juce::String &name, float x, float y, const juce::String &label, std::function<void()> press,
                          std::function<float()> lit, float labelSize)
{
    auto *b = new Button(name);
    owned.emplace_back(b); addAndMakeVisible(b); buttons.push_back(b);
    place(b, { (int)std::lround(x - 50), (int)std::lround(y - 50), 100, 100 });
    b->onPress = std::move(press);
    b->lit = std::move(lit);
    if (label.isNotEmpty()) text(x, y + Button::LED_DY - 17.0f, label, labelSize, PRINT);
    return b;
}

LedList *PanelView::leds(int p, juce::StringArray names, float x, float y, float w, float row)
{
    auto *l = new LedList(shell, p, std::move(names), row);
    owned.emplace_back(l); addAndMakeVisible(l); controls.push_back(l);
    place(l, { (int)std::lround(x), (int)std::lround(y - LedList::PAD), (int)std::lround(w), (int)std::lround(row * (float)l->names.size() + 2 * LedList::PAD) });
    return l;
}

/* a fader: its slot cut into the box (drawn with the face), the cap drawn as it moves; y: the slot's top, h: its length */
PFader *PanelView::fader(int p, const juce::String &label, float x, float y, float h)
{
    auto *f = new PFader(shell, [p] { return p; }, label);
    owned.emplace_back(f); addAndMakeVisible(f); controls.push_back(f);
    f->capScale = 1.22f;
    place(f, f->boundsFor(x, y, h));
    slots.push_back(juce::Rectangle<float>(x - 6.0f, y - 10.0f, 12.0f, h + 20.0f));
    if (label.isNotEmpty()) text(x, y - 40.0f, label, LS, PRINT);
    return f;
}

/* a group's name over its controls, a line each side of it (as the JP prints TONE CONTROL, DELAY) */
void PanelView::group(const juce::String &name, float x0, float x1, float y)
{
    auto f = Fonts::get().print(18.0f * 1.2f).withExtraKerningFactor(0.08f);   /* (as panelPrint draws it) */
    float w = juce::GlyphArrangement::getStringWidth(f, name), cx = (x0 + x1) * 0.5f;
    texts.push_back({ { cx, y }, name, 18.0f, 1, GROUP, false, 0.08f });
    float ly = y - 6.0f;
    lines.push_back({ { x0, ly, cx - w * 0.5f - 10.0f, ly }, 1.6f, GROUP });
    lines.push_back({ { cx + w * 0.5f + 10.0f, ly, x1, ly }, 1.6f, GROUP });
    lines.push_back({ { x0, ly, x0, ly + 9.0f }, 1.6f, GROUP });
    lines.push_back({ { x1, ly, x1, ly + 9.0f }, 1.6f, GROUP });
}

void PanelView::section(juce::Rectangle<float> r, const juce::String &name)
{
    frames.push_back({ r, 0 });
    if (name.isEmpty()) return;
    /* the name centred at the box's top, in the title colour; a click on it zooms (room for the magnifier after it) */
    const float size = 28.0f;
    auto font = Fonts::get().heading(size).withExtraKerningFactor(0.06f);
    float w = juce::GlyphArrangement::getStringWidth(font, name);
    float tx = r.getCentreX() - w * 0.5f, ty = r.getY() + 38.0f;
    text(tx, ty, name, size, TITLE, 0, true, 0.06f);
    auto tab = szoom::tabFor(name, font, tx, ty - size * 0.82f, size * 1.05f);
    sections.push_back({ r, tab, name });
}

std::vector<szoom::Section> PanelView::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (auto &x : sections) v.push_back({ x.r, x.title });
    return v;
}

juce::Rectangle<float> PanelView::sectionArea(const juce::String &name) const
{
    for (auto &x : sections) if (x.name.equalsIgnoreCase(name)) return x.r;
    return {};
}

/* ----------------------------------------------------------------------------------- layout --- */
void PanelView::build()
{
    auto &S = shell;
    auto &P = S.proc;
    auto onoff = [&P](int p) { return [&P, p] { return P.value(p) > 0.5f ? 1.0f : 0.0f; }; };
    auto toggle = [&S, &P](int p) {
        return [&S, &P, p] {
            auto *par = P.param(p);
            swtd::gestureBegin(par); P.setValue(p, P.value(p) > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(par);
            S.touched(p);
        };
    };
    auto setTo = [&S, &P](int p, float v) {
        return [&S, &P, p, v] { auto *par = P.param(p); swtd::gestureBegin(par); P.setValue(p, v); swtd::gestureEnd(par); S.touched(p); };
    };
    auto isVal = [&P](int p, int v) { return [&P, p, v] { return (int)std::lround(P.value(p)) == v ? 1.0f : 0.0f; }; };
    /* a key that steps a choice round (its LEDs show which) */
    auto stepper = [&S, &P](int p) {
        return [&S, &P, p] {
            int n = (int)jp_param_max(p) + 1, v = ((int)std::lround(P.value(p)) + 1) % n;
            auto *par = P.param(p); swtd::gestureBegin(par); P.setValue(p, (float)v); swtd::gestureEnd(par); S.touched(p);
        };
    };
    /* a tempo key: off, or the division chosen last (the VALUE dial picks another while the LCD shows it) */
    auto syncKey = [&S, &P](int p, int def) {
        return [&S, &P, p, def] {
            auto *par = P.param(p);
            int now = (int)std::lround(P.value(p));
            swtd::gestureBegin(par); P.setValue(p, now > 0 ? 0.0f : (float)def); swtd::gestureEnd(par);
            S.touched(p);
        };
    };
    auto withParam = [](Button *b, int p) { b->param = [p] { return p; }; return b; };

    /* The grid: every row has two lines of knobs or one, all sections' knobs on the same lines; faders 100 apart everywhere;
       in each section the same margin left and right. */
    const float FH = 250.0f;                     /* the faders' way */

    /* ================================================================ row 1: the name, EFFECTS (over OSC COMMON .. AMP ENVELOPE) */
    {
        const float y = R1, x = X0 + 550.0f, w = X1 - x, ky = y + 172.0f, p = 199.0f, gap = 57.5f;
        text(X0 + 14, y + 128, "YR-1998", 92.0f, BRAND, 0, true, 0.04f);
        text(X0 + 18, y + 174, "VIRTUAL ANALOG SYNTHESIZER", 19.0f, BRAND2, 0, false, 0.12f);
        text(X0 + 18, y + 214, "swtdr34mz", 23.0f, SUB, 0, true, 0.06f);
        section({ x, y, w, H1 }, "EFFECTS");
        /* nine places, evenly; a gap between the three groups, their brackets as wide as what is under them */
        auto at = [&](int k) { return x + 40.0f + p * 0.5f + p * (float)k + (k >= 2 ? gap : 0.0f) + (k >= 4 ? gap : 0.0f); };
        const float gy = y + 74.0f, in = 74.0f;
        group("TONE CONTROL", at(0) - in, at(1) + in, gy);
        knob([] { return P_BASS; }, "bass", at(0), ky, KD, true);
        knob([] { return P_TREBLE; }, "treble", at(1), ky, KD, true);
        group("MULTI-FX", at(2) - in, at(3) + in, gy);
        knob([] { return P_MFX_TYPE; }, "type", at(2), ky, KD, false, NMFX);
        knob([] { return P_MFX_LEVEL; }, "level", at(3), ky, KD);
        group("DELAY", at(4) - in, at(8) + in, gy);
        knob([] { return P_DLY_TYPE; }, "type", at(4), ky, KD, false, NDT);
        knob([] { return P_DLY_TIME; }, "time", at(5), ky, KD);
        knob([] { return P_DLY_FB; }, "feedback", at(6), ky, KD);
        knob([] { return P_DLY_LEVEL; }, "level", at(7), ky, KD);
        withParam(button("delay sync", at(8), ky, "tempo", syncKey(P_DLY_SYNC, 8), [&P] { return P.value(P_DLY_SYNC) > 0.5f ? 1.0f : 0.0f; }), P_DLY_SYNC);
    }

    /* ================================================================ row 2: LFO 1, OSC 1, OSC 2, FILTER, AMP */
    {
        float x = X0;
        const float y = R2, k1 = y + 160.0f, k2 = y + 332.0f, ly = y + 74.0f, lr = 38.0f;
        section({ x, y, 330, H2 }, "LFO 1");
        leds(P_L1_WAVE, { "tri", "saw", "square", "s&h" }, x + 24, ly, 150, lr);
        withParam(button("lfo1 wave", x + 62, k2, "wave", stepper(P_L1_WAVE), [] { return 0.0f; }), P_L1_WAVE);
        withParam(button("lfo1 sync", x + 146, k2, "tempo", syncKey(P_L1_SYNC, 9), [&P] { return P.value(P_L1_SYNC) > 0.5f ? 1.0f : 0.0f; }), P_L1_SYNC);
        knob([] { return P_L1_RATE; }, "rate", x + 248, k1, KD);
        knob([] { return P_L1_FADE; }, "fade", x + 248, k2, KD);

        x += 330 + G;
        section({ x, y, 480, H2 }, "OSC 1");
        leds(P_O1_WAVE, { "super saw", "triangle mod", "noise", "feedback osc", "square", "saw", "triangle" }, x + 24, ly, 204, lr);
        withParam(button("ring", x + 280, k1, "ring", toggle(P_RING), onoff(P_RING)), P_RING);
        withParam(button("osc1 wave", x + 280, k2, "wave", stepper(P_O1_WAVE), [] { return 0.0f; }), P_O1_WAVE);
        knob([] { return P_O1_C1; }, "control 1", x + 398, k1, KD);
        knob([] { return P_O1_C2; }, "control 2", x + 398, k2, KD);

        x += 480 + G;
        section({ x, y, 600, H2 }, "OSC 2");
        leds(P_O2_WAVE, { "square", "saw", "triangle", "noise" }, x + 24, ly, 160, lr);
        withParam(button("osc2 wave", x + 66, k2, "wave", stepper(P_O2_WAVE), [] { return 0.0f; }), P_O2_WAVE);
        withParam(button("osc2 sync", x + 150, k2, "sync", toggle(P_O2_SYNC), onoff(P_O2_SYNC)), P_O2_SYNC);
        knob([] { return P_O2_RANGE; }, "range", x + 326, k1, KD, true);
        knob([] { return P_O2_FINE; }, "fine", x + 502, k1, KD, true);
        knob([] { return P_O2_C1; }, "control 1", x + 326, k2, KD);
        knob([] { return P_O2_C2; }, "control 2", x + 502, k2, KD);

        x += 600 + G;
        section({ x, y, 646, H2 }, "FILTER");
        fader(P_F_CUT, "cutoff", x + 80, y + 134, FH);
        fader(P_F_RES, "resonance", x + 200, y + 134, FH);
        /* (the lists over their knobs, each as a block in the knob's middle) */
        leds(P_F_SLOPE, { "-12 dB", "-24 dB" }, x + 360 - 62, ly + 19, 140, lr);
        leds(P_F_TYPE, { "hpf", "bpf", "lpf" }, x + 544 - 46, ly, 118, lr);
        knob([] { return P_F_KEY; }, "key follow", x + 360, k2, KD, true);
        knob([] { return P_F_LFO1; }, "lfo 1 depth", x + 544, k2, KD, true);

        x += 646 + G;
        section({ x, y, X1 - x, H2 }, "AMP");
        const float w = X1 - x;
        knob([] { return P_A_LEVEL; }, "level", x + w * 0.5f - 88, k1, KD);
        knob([] { return P_A_VEL; }, "velocity", x + w * 0.5f + 88, k1, KD);
        knob([] { return P_A_LFO1; }, "lfo 1 depth", x + w * 0.5f, k2, KD, true);
    }

    /* ================================================================ row 3: MODULATION, PORTAMENTO, OSC COMMON, the envelopes */
    {
        float x = X0;
        const float y = R3, k1 = y + 166.0f, k2 = y + 344.0f, fy = y + 138.0f;
        section({ x, y, 330, H3 }, "MODULATION");
        const char *dn[3] = { "pitch", "filter", "amp" };
        for (int k = 0; k < 3; k++) {
            float by = k1 - 12.0f + (float)k * 101.0f;
            button(juce::String("lfo2 ") + dn[k], x + 62, by, {}, [&S, k] { S.lfo2Dst = k; S.touched(S.lfo2Target()); }, [&S, &P, k] {
                if (S.lfo2Dst == k) return 1.0f;
                /* (a destination in use, dimly) */
                int p = k == 0 ? P_L2_PITCH : k == 1 ? P_L2_FILTER : P_L2_AMP;
                return jp_u127(P.value(p)) != 64 ? 0.22f : 0.0f;
            });
            text(x + 100, by + 14.0f, dn[k], LS, PRINT, 0);
        }
        knob([] { return P_L2_RATE; }, "rate", x + 248, k1, KD);
        knob([&S] { return S.lfo2Target(); }, "depth", x + 248, k2, KD, true);

        x += 330 + G;
        section({ x, y, 200, H3 }, "PORTAMENTO");
        withParam(button("porta", x + 100, k1, "on", toggle(P_PORTA), onoff(P_PORTA)), P_PORTA);
        knob([] { return P_PORTA_TIME; }, "time", x + 100, k2, KD);

        x += 200 + G;
        section({ x, y, 520, H3 }, "OSC COMMON");
        knob([] { return P_SHIFT; }, "osc shift", x + 90, k1, KD, true, 5);
        knob([] { return P_WHEEL_LFO; }, "wheel vibrato", x + 260, k1, KD);
        knob([] { return P_AT_CUT; }, "a.touch cutoff", x + 430, k1, KD, true);
        knob([] { return P_BALANCE; }, "balance", x + 90, k2, KD, true);
        knob([] { return P_XMOD; }, "x-mod depth", x + 260, k2, KD);
        knob([] { return P_P_LFO1; }, "lfo 1 depth", x + 430, k2, KD, true);

        x += 520 + G;
        section({ x, y, 330, H3 }, "PITCH ENVELOPE");
        const int pe[3] = { P_P_ENV, P_P_A, P_P_D };
        const char *pn[3] = { "depth", "A", "D" };
        for (int k = 0; k < 3; k++) fader(pe[k], pn[k], x + 165 + ((float)k - 1.0f) * 100.0f, fy, FH);

        x += 330 + G;
        section({ x, y, 620, H3 }, "FILTER ENVELOPE");
        const int fe[6] = { P_F_ENV, P_F_A, P_F_D, P_F_S, P_F_R, P_F_VEL };
        const char *fn[6] = { "depth", "A", "D", "S", "R", "velo" };
        for (int k = 0; k < 6; k++) fader(fe[k], fn[k], x + 310 + ((float)k - 2.5f) * 100.0f, fy, FH);

        x += 620 + G;
        section({ x, y, X1 - x, H3 }, "AMP ENVELOPE");
        const int ae[4] = { P_A_A, P_A_D, P_A_S, P_A_R };
        const char *an[4] = { "A", "D", "S", "R" };
        for (int k = 0; k < 4; k++) fader(ae[k], an[k], (x + X1) * 0.5f + ((float)k - 1.5f) * 100.0f, fy, FH);
    }

    /* ================================================================ row 4: CONTROL, VOLUME, PATCH, ARPEGGIATOR */
    {
        float x = X0;
        const float y = R4, ky = y + 184.0f;
        section({ x, y, 590, H4 }, "CONTROL");
        withParam(button("mono", x + 66, ky, "mono", toggle(P_MONO), onoff(P_MONO)), P_MONO);
        withParam(button("legato", x + 156, ky, "legato", toggle(P_LEGATO), onoff(P_LEGATO)), P_LEGATO);
        withParam(button("unison", x + 246, ky, "unison", toggle(P_UNISON), onoff(P_UNISON)), P_UNISON);
        knob([] { return P_UNI_DETUNE; }, "detune", x + 366, ky, KD);
        knob([] { return P_BEND; }, "bend", x + 498, ky, KD, false, 25);

        x += 590 + G;
        section({ x, y, 230, H4 }, "VOLUME");
        knob([] { return P_VOLUME; }, "level", x + 115, ky, KD);

        x += 230 + G;
        section({ x, y, 836, H4 }, "PATCH");
        addAndMakeVisible(vfd);
        place(&vfd, { (int)(x + 50), (int)(y + 106), 360, 130 });
        frames.push_back({ { x + 50, y + 106, 360, 130 }, 2 });
        {
            const float dx = x + 502;
            auto *dial = new DataKnob(S, 88);
            owned.emplace_back(dial);
            addAndMakeVisible(dial);
            place(dial, { (int)(dx - 79), (int)(ky - 79), 158, 158 });
            dots.push_back({ { dx, ky }, 88 * 0.5f + 12.0f, -1, false });
            text(dx, ky - 44 - 21, "value", LS, PRINT);
        }
        /* (three keys, the two below in the gaps between them) */
        struct PK { const char *n; float px, py; };
        const PK pk[5] = { { "dec", 610, 134 }, { "inc", 696, 134 }, { "studio", 782, 134 }, { "write", 653, 240 }, { "compare", 739, 240 } };
        for (int k = 0; k < 5; k++) {
            std::function<void()> f;
            std::function<float()> l = [] { return 0.0f; };
            switch (k) {
            case 0: f = [&S] { S.stepPatch(-1); }; break;
            case 1: f = [&S] { S.stepPatch(1); }; break;
            case 2: f = [&S] { S.setStudio(!S.studioOpen()); }; l = [&S] { return S.studioOpen() ? 1.0f : 0.0f; }; break;
            case 3: f = [&S] { S.startWrite(); }; break;
            default: f = [&S, &P] { P.toggleCompare(); S.lastTouched = -1; S.message.clear(); }; l = [&P] { return P.comparing ? 1.0f : 0.0f; }; break;
            }
            button(juce::String("patch ") + pk[k].n, x + pk[k].px, y + pk[k].py, pk[k].n, f, l, 20.0f);
        }

        x += 836 + G;
        section({ x, y, X1 - x, H4 }, "ARPEGGIATOR");
        withParam(button("arp on", x + 66, ky, "on", toggle(P_ARP_ON), [&P] {
            if (P.value(P_ARP_ON) < 0.5f) return 0.0f;
            /* (playing: it blinks with the steps) */
            int st = P.arpStep.load();
            return st < 0 || (st & 1) == 0 ? 1.0f : 0.45f;
        }), P_ARP_ON);
        withParam(button("arp hold", x + 156, ky, "hold", toggle(P_ARP_HOLD), onoff(P_ARP_HOLD)), P_ARP_HOLD);
        withParam(button("arp sync", x + 246, ky, "host sync", toggle(P_ARP_SYNC), onoff(P_ARP_SYNC), 20.0f), P_ARP_SYNC);
        knob([] { return P_ARP_TEMPO; }, "tempo", x + 366, ky, KD);
        knob([] { return P_ARP_MODE; }, "mode", x + 496, ky, KD, false, NAM);
        knob([] { return P_ARP_RANGE; }, "range", x + 626, ky, KD, false, 4);
        knob([] { return P_ARP_BEAT; }, "beat", x + 756, ky, KD, false, JP_NBEAT);
    }
    /* the line along the bottom, the maker's plaque at its right */
    {
        float y = R4 + H4 + 46.0f;
#ifdef JucePlugin_VersionString
        text(X0 + 4, y, juce::String("VERSION ") + JucePlugin_VersionString + "   |   UP TO 16 VOICES   |   SUPER SAW - FEEDBACK OSC - TRI MOD", 17.5f, SUB, 0, false, 0.1f);
#else
        text(X0 + 4, y, "UP TO 16 VOICES   |   SUPER SAW - FEEDBACK OSC - TRI MOD", 17.5f, SUB, 0, false, 0.1f);
#endif
        plaque = { X1 - 64, y - 6 };
        /* PHONE: the phone remote's QR code, on this line left of the plaque */
        phone = S.proc.remote.makeButton(juce::Colour(0xffe6e8ea), juce::Colour(0xff1d2024));
        place(phone.get(), phoneArea().toNearestInt());
        addAndMakeVisible(*phone);
    }
}

/* the rectangles the print and the parts take (the overlap check) */
std::vector<PanelView::Box> PanelView::boxes() const
{
    std::vector<Box> v;
    auto &F = Fonts::get();
    for (auto &t : texts) {
        auto font = panelPrint(t);
        float w = juce::GlyphArrangement::getStringWidth(font, t.s);
        float x = t.just == 1 ? t.at.x - w * 0.5f : t.just == 2 ? t.at.x - w : t.at.x;
        v.push_back({ { x, t.at.y - font.getAscent() * 0.78f, w, font.getAscent() * 0.78f + font.getDescent() * 0.6f }, "print '" + t.s + "'", 0 });
    }
    for (auto *c : controls) {
        if (auto *k = dynamic_cast<Knob *>(c)) {
            auto ctr = k->getBounds().toFloat().getCentre();
            float r = k->diameter * 0.5f + 16.0f;
            v.push_back({ { ctr.x - r, ctr.y - r, r * 2, r * 2 }, "knob " + k->label, 1 });
        } else if (auto *l = dynamic_cast<LedList *>(c)) {
            auto f = Fonts::get().print(LedList::PRINT);
            float w = 0;
            for (auto &n : l->names) w = juce::jmax(w, juce::GlyphArrangement::getStringWidth(f, n));
            auto b = l->getBounds().toFloat().reduced(0.0f, LedList::PAD);
            v.push_back({ b.withWidth(37.0f + w), "leds " + l->names[0], 1 });
        }
    }
    for (auto *b : buttons) {
        auto c = b->getBounds().toFloat().getCentre();
        v.push_back({ { c.x - Button::KW * 0.5f - 3, c.y + Button::LED_DY - 6, Button::KW + 6, Button::KEY_DY + Button::KH * 0.5f + 3 - (Button::LED_DY - 6) }, "key " + b->name, 1 });
    }
    v.push_back({ vfd.getBounds().toFloat().expanded(15.0f), "the LCD", 1 });
    for (auto &f : frames) if (f.kind != 2) v.push_back({ f.r, "frame", 2 });
    for (auto *c : controls)
        if (auto *f = dynamic_cast<PFader *>(c)) {
            auto t = f->track().translated((float)f->getX(), (float)f->getY());
            v.push_back({ { t.getCentreX() - 27.0f * f->capScale, t.getY() - 17.0f * f->capScale, 54.0f * f->capScale, t.getHeight() + 34.0f * f->capScale }, "fader " + f->label, 1 });
        }
    return v;
}

/* --------------------------------------------------------------------------------- the face --- */
static juce::Image makeCoat(float s, const std::atomic<bool> *abort, const std::vector<jp_art::Zone> &zones, juce::Rectangle<float> part = {})
{
    /* where hands go: the cutoff, the patch keys and VALUE, OSC 1's knobs, the delay; fingerprints near them, never on a
       knob (the knobs are drawn over the coat) */
    std::vector<juce::Rectangle<float>> wear = { { 1560, 340, 230, 340 }, { 1440, 1210, 330, 250 }, { 1900, 790, 340, 300 }, { 860, 340, 140, 300 }, { 100, 1210, 290, 230 } };
    /* (fingerprints on the body, where hands reach past the boxes: at the name, on the ears, along the bottom) */
    std::vector<jp_art::Print> prints = { { { 590, 170 }, 9.0f, 1.2f, 13 }, { { 2678, 900 }, 9.0f, 0.1f, 14 }, { { 960, 1512 }, 8.5f, -0.6f, 16 }, { { 34, 520 }, 8.5f, 0.5f, 15 } };
    return jp_art::paint((int)PanelView::W, (int)PanelView::H, s, BODY, 0x8080u, jp_art::LAMP, wear, prints, abort, 0.85f, 0.35f, part, &zones);
}

void PanelView::composeFace(float s)
{
    faceScale = s;
    face = swtd::picture(juce::Image::ARGB, (int)std::lround(W * s), (int)std::lround(H * s), true);
    juce::Graphics fg(face);
    fg.addTransform(juce::AffineTransform::scale(s));
    paintFace(fg, *coatImg, { 0, 0, W, H });
}

void PanelView::renderFaceNow(float s)
{
    if (coatImg == nullptr || coatScale < s - 0.01f) { delete coatImg; coatImg = new juce::Image(makeCoat(s, nullptr, zones())); coatScale = s; }
    composeFace(s);
}

void PanelView::startUpgrade(float s)
{
    if (upgrader.joinable()) upgrader.join();
    delete upgraded.exchange(nullptr);
    upgrading = true;
    upgradedScale = s;
    upgrader = std::thread([this, s, z = zones()] {
        auto *im = new juce::Image(makeCoat(s, &abortUpgrade, z));
        if (abortUpgrade.load() || !im->isValid()) { delete im; return; }
        delete upgraded.exchange(im);
    });
}

/* (on the message thread, from tick: the finer picture, when the thread has it) */
void PanelView::takeUpgrade()
{
    auto *im = upgraded.exchange(nullptr);
    if (im == nullptr) return;
    if (upgrader.joinable()) upgrader.join();
    const float s = upgradedScale;
    if (s > coatScale) { delete coatImg; coatImg = new juce::Image(*im); coatScale = s; }
    delete im;
    upgrading = false;
    composeFace(coatScale);
    repaint();
}

void PanelView::paintFace(juce::Graphics &g, const juce::Image &coat, juce::Rectangle<float> coatArea)
{
    auto &F = Fonts::get();
    g.fillAll(Colour(0xff0a0a0b));
    juce::Path panelShape;
    panelShape.addRoundedRectangle(2.0f, 2.0f, W - 4.0f, H - 6.0f, 7.0f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(panelShape);
        g.drawImage(coat, coatArea, juce::RectanglePlacement::stretchToFit);
    }
    /* the edge of the panel: rolled, light along the top, dark under */
    g.setColour(Colour(0x55f0f6ff)); g.drawLine(10, 3.2f, W - 10, 3.2f, 1.2f);
    g.setColour(Colour(0x90000000)); g.strokePath(panelShape, juce::PathStrokeType(1.6f));
    g.setColour(Colour(0x40000000)); g.drawLine(10, H - 5.0f, W - 10, H - 5.0f, 2.0f);

    /* the sections: dark boxes printed on the body, their edge catching a little light; the display's window */
    for (auto &f : frames) {
        if (f.kind == 0) {
            /* (the box itself is ink in the coat - see zones(); here only the ink's thin edge catching the light) */
            auto r = f.r;
            g.setColour(BOX_EDGE); g.drawRoundedRectangle(r.reduced(0.6f), 9.0f, 0.8f);
        } else if (f.kind == 2) {
            jp_parts::bezel(g, f.r);
        }
    }
    for (auto &l : lines) { g.setColour(l.c); g.drawLine(l.l, l.w); }
    /* the faders' slots: cut into the box, a scale printed beside each, rubbed thin where the thumbs go */
    {
        juce::Random rnd(0x5107u);
        for (auto &sl : slots) {
            jp_parts::slot(g, sl);
            const float worn = 0.55f + 0.45f * rnd.nextFloat();
            for (int q = 0; q <= 10; q++) {
                float yy = sl.getY() + 10.0f + (sl.getHeight() - 20.0f) * (float)q / 10.0f;
                float len = (q % 5 == 0) ? 12.0f : 7.0f;
                float a = (q >= 3 && q <= 7) ? worn * (0.75f + 0.25f * rnd.nextFloat()) : 0.9f + 0.1f * rnd.nextFloat();
                g.setColour(SCALE.withAlpha(a * 0.85f));
                g.drawLine(sl.getX() - 14.0f - len, yy, sl.getX() - 14.0f, yy, (q % 5 == 0) ? 2.0f : 1.4f);
            }
        }
    }
    /* the knobs' scales: white strokes round them as the JP prints them (a choice: one for each step), the ends and
       a bipolar knob's middle longer */
    for (auto &d : dots) {
        if (d.steps < 0) continue;
        int n = d.steps > 1 && d.steps <= 16 ? d.steps : 21;
        for (int q = 0; q < n; q++) {
            float t = n > 1 ? (float)q / (float)(n - 1) : 0.5f;
            float a = (-0.75f + 1.5f * t) * PI;
            bool major = q == 0 || q == n - 1 || (d.centre && n == 21 && q == 10);
            float r0 = d.r + 1.0f, r1 = d.r + (major ? 11.0f : 7.0f);
            float sx = std::sin(a), sy = -std::cos(a);
            g.setColour(SCALE); g.drawLine(d.c.x + sx * r0, d.c.y + sy * r0, d.c.x + sx * r1, d.c.y + sy * r1, major ? 2.0f : 1.3f);
        }
    }
    /* the print: white ink on the lacquer, a hair of shadow */
    for (auto &t : texts) {
        auto font = panelPrint(t);
        float w = juce::GlyphArrangement::getStringWidth(font, t.s);
        float x = t.just == 1 ? t.at.x - w * 0.5f : t.just == 2 ? t.at.x - w : t.at.x;
        g.setFont(font);
        g.setColour(Colour(0x50000000));
        g.drawSingleLineText(t.s, (int)std::lround(x + 0.6f), (int)std::lround(t.at.y + 0.8f));
        g.setColour(t.c);
        g.drawSingleLineText(t.s, (int)std::lround(x), (int)std::lround(t.at.y));
    }
    /* the rack ears: slots each side, a screw in two of them, the scratches screws leave */
    for (int side = 0; side < 2; side++) {
        float x = side ? W - EAR * 0.5f : EAR * 0.5f;
        for (float y : { 0.1f, 0.5f, 0.9f }) jp_parts::rackSlot(g, { x, H * y });
    }
    jp_parts::rackScrew(g, { EAR * 0.5f - 6, H * 0.1f }, 0);
    jp_parts::rackScrew(g, { W - EAR * 0.5f + 5, H * 0.9f }, 1);
    jp_art::scratch(g, { 20, H * 0.1f - 22 }, -0.25f, 26, 0.3f, 0.55f, 0x51u);
    jp_art::scratch(g, { 26, H * 0.1f + 28 }, 0.15f, 18, -0.2f, 0.35f, 0x52u);
    jp_art::scratch(g, { W - 66, H * 0.9f - 24 }, 0.4f, 22, 0.2f, 0.5f, 0x53u);
    jp_art::scratch(g, { 1400, H - 12 }, 0.02f, 34, 0.1f, 0.3f, 0x55u);
    /* what has settled on it since it was wiped last (under the knobs and caps: those are drawn on top) */
    {
        std::vector<juce::Rectangle<float>> feet, print;
        for (auto &b : boxes()) if (b.kind == 0) print.push_back(b.r);
        for (auto &sl : slots) feet.push_back(sl.expanded(10.0f, 0.0f));
        for (auto &d : dots) feet.push_back(juce::Rectangle<float>(d.r * 1.5f, d.r * 2.2f).withCentre(d.c));
        for (auto &f : frames) if (f.kind == 0) feet.push_back(f.r.reduced(10.0f, 4.0f));
        jp_parts::dust(g, { 6, 6, W - 12, H - 12 }, feet, 0xD057u, print);
    }
    /* the maker's plaque */
    if (tag.isValid()) {
        float pw = 116.0f, ph = pw * (float)tag.getHeight() / (float)juce::jmax(1, tag.getWidth());
        auto r = juce::Rectangle<float>(pw, ph).withCentre(plaque);
        jp_art::recess(g, r.expanded(3), 3.0f, 3.0f);
        g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r.expanded(3), 3.0f);
        g.drawImage(tag, r);
        g.setColour(Colour(0x16ffffff)); g.fillRect(r.withHeight(r.getHeight() * 0.3f));
    }
}

void PanelView::paint(juce::Graphics &g)
{
    const float density = g.getInternalContext().getPhysicalPixelScaleFactor();
    /* (under a zoom the whole picture stays about the size it has without it; the section is drawn sharp below) */
    const float full = sharp.fullCapped(density, W, H, 24.0f);
    const float need = juce::jlimit(1.0f, 2.5f, std::ceil(full * 2.0f) / 2.0f);
    if (!face.isValid()) {
        float s0 = juce::jmin(need, 1.0f);
        if (coatImg == nullptr || coatScale < s0 - 0.01f) { delete coatImg; coatImg = new juce::Image(makeCoat(s0, nullptr, zones())); coatScale = s0; }
        composeFace(coatScale);
    }
    if (need > faceScale + 0.01f && !upgrading && !sharp.moving) {
        if (coatScale >= need - 0.01f) composeFace(coatScale);
        else startUpgrade(need);
    }
    g.drawImage(face, juce::Rectangle<float>(0, 0, W, H), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, density, faceScale, [this](juce::Graphics &zg, float zd) {
        /* the shown section's coat made anew at its size (the grain, the oil, the dust where they are on the whole) */
        auto part = sharp.r.expanded(4.0f).getIntersection({ 0, 0, W, H });
        auto coat = makeCoat(juce::jmin(zd, 3.5f), nullptr, zones(), part);
        paintFace(zg, coat, part);
    });
}

/* the section boxes, as printed into the coat */
std::vector<jp_art::Zone> PanelView::zones() const
{
    std::vector<jp_art::Zone> z;
    for (auto &f : frames) if (f.kind == 0) z.push_back({ f.r, 7.0f, BOX, 0.8f });
    return z;
}

/* the room's light over all of it - the knobs, faders and keys included (a section under the zoom too) */
void PanelView::paintOverChildren(juce::Graphics &g) { jp_art::roomLight(g, { 0, 0, W, H }, jp_art::LAMP); }

void PanelView::tick()
{
    takeUpgrade();
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *b : buttons) b->refresh();
    vfd.refresh();
}
