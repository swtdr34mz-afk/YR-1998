/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (YR-1998) */
/* YR-1998's MPC skin, drawn with the VST3's own art (src/Art.cpp: the blue lacquer with its black printed boxes;
 * src/Parts.cpp: the knobs, slider caps, slots, keys and LEDs rendered in 3D; src/Theme.h: the colours): each page
 * laid out as sections side by side, filling the screen (the knobs as large as their cell allows, for a finger on the
 * MPC Live 3's small screen), then cut up: its background (the lacquer, the boxes, titles and names, the knobs'
 * bodies, the slots, the maker's tag) and every control at every value (a knob's pointer or a slider's cap as a film
 * strip; a key a look a value; a choice of up to four a key each, longer ones a key that steps). manifest.json says
 * what each picture is, where it goes and which MPC parameter it shows, for make_skin.py. With --preview, a picture
 * of each page as the MPC shows it, with the function keys under it.
 *
 *   OSC       the oscillators;  again: PITCH (pitch modulation, portamento, bend)     (function key 1)
 *   FILTER    the filter and its envelope;  again: AMP (its envelope, level, tone)    (2)
 *   LFO       LFO 1, LFO 2                                                            (3)
 *   FX        multi-FX, delay                                                         (4)
 *   ARP       the arpeggiator;  again: MENU (voice, engine, INIT)                     (5)
 *
 *   yr1998_skin_render <out folder> [--preview] [factory sound]                                              */
#include "../../src/Art.h"
#include "../../src/Parts.h"
#include "../../src/Theme.h"
#include "jp.h"
#include "presets.h"
#include "BinaryData.h"
#include <vector>

using juce::Colour;
using juce::Rectangle;
namespace {
constexpr int TW = 1280, TH = 628;
constexpr float S = 1.5f, W = TW / S, H = TH / S;
constexpr int P_INIT = -2;               /* the MPC plugin's own */

int mpcIndex(int p)                      /* (mpc/plugin/src/Yr1998Mpc.cpp) */
{
    if (p == P_INIT) return JP_NPARAM;
    return p == P_VOLUME ? 0 : p < P_VOLUME ? p + 1 : p;
}

/* ------------------------------------------------------------------------------- the fonts --- */
juce::Typeface::Ptr tfLabel, tfTitle;
juce::Font printFont(float h) { return juce::Font(juce::FontOptions(tfLabel).withHeight(h * 1.15f)).withExtraKerningFactor(0.02f); }
juce::Font headFont(float h) { return juce::Font(juce::FontOptions(tfTitle).withHeight(h)).withExtraKerningFactor(0.05f); }
void text(juce::Graphics &g, const juce::String &s, juce::Point<float> c, const juce::Font &f, float room = 0)
{
    auto font = f;
    float w = juce::GlyphArrangement::getStringWidth(font, s);
    if (room > 0 && w > room) { font = font.withHorizontalScale(juce::jmax(0.7f, room / w)); w = room; }
    g.setFont(font);
    g.drawText(s, Rectangle<float>(c.x - w * 0.5f - 4.0f, c.y - font.getHeight() * 0.5f, w + 8.0f, font.getHeight()),
               juce::Justification::centred, false);
}

enum Kind { KNOB, FADER, TOGGLE, RADIO, CYCLE, PRESS };
struct Ctl { int p; Kind k; const char *label; };
struct Sec { const char *title; std::vector<Ctl> c; int cols = 2; bool keysTop = false; };   /* keysTop: the keys in a row over the knobs */
struct Page { const char *name; int key, sub; std::vector<Sec> s; std::vector<std::vector<int>> q; };

const char *KEYS[6] = { "OSC", "FILTER", "LFO", "FX", "ARP", "" };
const char *SUBS[6] = { "PITCH", "AMP", "", "", "MENU", "" };

std::vector<Page> pages()
{
    return {
        { "OSC", 0, 0, {
            { "OSC 1", { { P_O1_C1, KNOB, "CONTROL 1" }, { P_O1_C2, KNOB, "CONTROL 2" }, { P_O1_WAVE, CYCLE, "WAVE" } }, 1, true },
            { "OSC 2", { { P_O2_RANGE, KNOB, "RANGE" }, { P_O2_FINE, KNOB, "FINE" }, { P_O2_C1, KNOB, "CONTROL 1" },
                         { P_O2_C2, KNOB, "CONTROL 2" }, { P_O2_WAVE, CYCLE, "WAVE" }, { P_O2_SYNC, TOGGLE, "SYNC" },
                         { P_RING, TOGGLE, "RING" } }, 2, true },
            { "MIX", { { P_BALANCE, KNOB, "BALANCE" }, { P_XMOD, KNOB, "X-MOD" }, { P_SHIFT, CYCLE, "SHIFT" } }, 1, true } },
          { { P_O1_C1, P_O1_C2, P_BALANCE, P_XMOD }, { P_O2_RANGE, P_O2_FINE, P_O2_C1, P_O2_C2 } } },
        { "PITCH", 0, 1, {
            { "PITCH MOD", { { P_P_LFO1, KNOB, "LFO 1" }, { P_P_ENV, KNOB, "ENV DEPTH" }, { P_P_A, KNOB, "ATTACK" },
                             { P_P_D, KNOB, "DECAY" } }, 2 },
            { "PORTAMENTO", { { P_PORTA_TIME, KNOB, "TIME" }, { P_PORTA, TOGGLE, "PORTA" } }, 1, true },
            { "CONTROL", { { P_BEND, KNOB, "BEND RANGE" }, { P_WHEEL_LFO, KNOB, "WHEEL VIB" } }, 1 } },
          { { P_P_LFO1, P_P_ENV, P_P_A, P_P_D }, { P_PORTA_TIME, P_BEND, P_WHEEL_LFO, -1 } } },
        { "FILTER", 1, 0, {
            { "FILTER", { { P_F_CUT, KNOB, "CUTOFF" }, { P_F_RES, KNOB, "RESONANCE" }, { P_F_ENV, KNOB, "ENV DEPTH" },
                          { P_F_KEY, KNOB, "KEY FOLLOW" }, { P_F_LFO1, KNOB, "LFO 1" }, { P_F_VEL, KNOB, "VELOCITY" },
                          { P_F_TYPE, RADIO, "TYPE" }, { P_F_SLOPE, RADIO, "SLOPE" } }, 3, true },
            { "FILTER ENV", { { P_F_A, FADER, "A" }, { P_F_D, FADER, "D" }, { P_F_S, FADER, "S" }, { P_F_R, FADER, "R" } } } },
          { { P_F_CUT, P_F_RES, P_F_ENV, P_F_KEY }, { P_F_A, P_F_D, P_F_S, P_F_R }, { P_F_LFO1, P_F_VEL, P_AT_CUT, -1 } } },
        { "AMP", 1, 1, {
            { "AMP ENV", { { P_A_A, FADER, "A" }, { P_A_D, FADER, "D" }, { P_A_S, FADER, "S" }, { P_A_R, FADER, "R" } } },
            { "AMP", { { P_A_LEVEL, KNOB, "LEVEL" }, { P_A_LFO1, KNOB, "LFO 1" }, { P_A_VEL, KNOB, "VELOCITY" },
                       { P_AT_CUT, KNOB, "AFTERTOUCH" } }, 2 },
            { "TONE", { { P_BASS, KNOB, "BASS" }, { P_TREBLE, KNOB, "TREBLE" } }, 1 } },
          { { P_A_A, P_A_D, P_A_S, P_A_R }, { P_A_LEVEL, P_A_LFO1, P_A_VEL, P_AT_CUT }, { P_BASS, P_TREBLE, -1, -1 } } },
        { "LFO", 2, 0, {
            { "LFO 1", { { P_L1_RATE, KNOB, "RATE" }, { P_L1_FADE, KNOB, "FADE" }, { P_L1_WAVE, RADIO, "WAVE" },
                         { P_L1_SYNC, CYCLE, "SYNC" } }, 1 },
            { "LFO 2", { { P_L2_RATE, KNOB, "RATE" }, { P_L2_PITCH, KNOB, "PITCH" }, { P_L2_FILTER, KNOB, "FILTER" },
                         { P_L2_AMP, KNOB, "AMP" } }, 2 } },
          { { P_L1_RATE, P_L1_FADE, -1, -1 }, { P_L2_RATE, P_L2_PITCH, P_L2_FILTER, P_L2_AMP } } },
        { "FX", 3, 0, {
            { "MULTI-FX", { { P_MFX_LEVEL, KNOB, "LEVEL" }, { P_MFX_TYPE, CYCLE, "TYPE" } }, 1, true },
            { "DELAY", { { P_DLY_TIME, KNOB, "TIME" }, { P_DLY_FB, KNOB, "FEEDBACK" }, { P_DLY_LEVEL, KNOB, "LEVEL" },
                         { P_DLY_TYPE, CYCLE, "TYPE" }, { P_DLY_SYNC, CYCLE, "SYNC" } }, 3, true } },
          { { P_MFX_LEVEL, P_DLY_TIME, P_DLY_FB, P_DLY_LEVEL } } },
        { "ARP", 4, 0, {
            { "ARPEGGIATOR", { { P_ARP_TEMPO, KNOB, "TEMPO" }, { P_ARP_ON, TOGGLE, "ARP" }, { P_ARP_HOLD, TOGGLE, "HOLD" },
                               { P_ARP_SYNC, TOGGLE, "HOST SYNC" }, { P_ARP_BEAT, CYCLE, "PATTERN" } }, 1 },
            { "MODE", { { P_ARP_MODE, RADIO, "MODE" } }, 1 },
            { "RANGE", { { P_ARP_RANGE, RADIO, "RANGE" } }, 1 } },
          { { P_ARP_TEMPO, -1, -1, -1 } } },
        { "MENU", 4, 1, {
            { "VOICE", { { P_UNI_DETUNE, KNOB, "UNI DETUNE" }, { P_MONO, TOGGLE, "MONO" }, { P_LEGATO, TOGGLE, "LEGATO" },
                         { P_UNISON, TOGGLE, "UNISON" } }, 1 },
            { "ENGINE", { { P_VCM, KNOB, "VCM" }, { P_TUNE, KNOB, "MASTER TUNE" }, { P_VOICES, CYCLE, "VOICES" } }, 1 },
            { "OUTPUT", { { P_VOLUME, KNOB, "VOLUME" }, { P_INIT, PRESS, "INIT" } }, 1, true } },
          { { P_UNI_DETUNE, P_VCM, P_TUNE, P_VOLUME } } },
    };
}

/* ------------------------------------------------------------------------------ the values --- */
int V[JP_NPARAM + 1];
int &val(int p) { return V[p == P_INIT ? JP_NPARAM : p]; }
bool knobKind(int p) { return p >= 0 && jp_param_info(p)->kind <= PK_BI; }
int lo(int) { return 0; }
int hi(int p) { return p < 0 ? 1 : knobKind(p) ? 127 : juce::jmax(1, jp_param_info(p)->count - 1); }
bool listed(int p) { return p < 0 || !knobKind(p); }
int steps(int p) { return hi(p) - lo(p) + 1; }
bool bipolar(int p) { return p >= 0 && jp_param_info(p)->kind == PK_BI; }
float plainOf(int p, int v) { return knobKind(p) ? (float)v / 127.0f : (float)v; }
juce::String vtext(int p, int v)
{
    if (p < 0) return v ? "ON" : "OFF";
    char t[64];
    jp_value_text(p, plainOf(p, v), t, (int)sizeof t);
    return juce::String(t).toUpperCase();
}
juce::uint32 seedOf(int p, int salt) { return (juce::uint32)(p * 2654435761u) ^ (juce::uint32)(salt * 40503u); }

/* --------------------------------------------------------------------------- the geometry --- */
constexpr float KW = 78.0f, FW = 54.0f, BCOL = 132.0f, CELL_H = 60.0f, GROUP_GAP = 14.0f, GROUP_LABEL = 16.0f;
constexpr float FADER_Y = 96.0f, FADER_LEN = 226.0f, CAPS = 1.2f;   /* CAPS: the slider cap's scale (54 x 34 units) */

struct Item {
    enum IK { IKNOB, IFADER, ITOGGLE, IRADIO, ICYCLE, IPRESS } k;
    int p, choice = 0;
    juce::String label;
    Rectangle<float> r;                  /* knob: its cap (the pointer's room); fader: the cap's travel and width; a key */
    float d = 56.0f, cx = 0;
};
struct Txt { juce::Point<float> c; juce::String s; float h, room; };
struct Sect { Rectangle<float> r; juce::String title; };
struct Layout { std::vector<Item> items; std::vector<Sect> secs; std::vector<Txt> texts; };

/* a section's width: its knobs' and sliders' columns (they grow with the room) and its keys' column (fixed) */
float flexWidth(const Sec &s)
{
    int nk = 0, nf = 0;
    for (auto &c : s.c) { if (c.k == KNOB) nk++; else if (c.k == FADER) nf++; }
    return (float)nf * FW + (float)(nk ? juce::jmin(s.cols, nk) : 0) * KW;
}
float fixedWidth(const Sec &s)
{
    bool keys = false;
    for (auto &c : s.c) keys |= c.k != KNOB && c.k != FADER;
    return (keys && (!s.keysTop || flexWidth(s) == 0) ? BCOL : 0.0f) + 24.0f;
}

Layout layout(const Page &pg)
{
    Layout L;
    /* the whole width: the knobs' and sliders' columns take what the keys leave (room for fingers) */
    float flex = 0, fixed = 0;
    for (auto &s : pg.s) { flex += flexWidth(s); fixed += fixedWidth(s); }
    const float gap = 10.0f, avail = W - 20.0f - gap * (float)(pg.s.size() - 1);
    float grow = flex > 0 ? juce::jmax(0.85f, (avail - fixed) / flex) : 1.0f;
    if (flex == 0) fixed = avail;
    float spare = juce::jmax(0.0f, avail - fixed - flex * grow);
    float x = 10.0f + spare * 0.5f;
    const float ptop = 10.0f, pbot = H - 26.0f, top = ptop + 46.0f, bottom = pbot - 12.0f;
    for (auto &s : pg.s) {
        float w = flexWidth(s) * grow + fixedWidth(s);
        if (flex == 0) w = avail / (float)pg.s.size();
        else if (flexWidth(s) == 0) w += spare / (float)pg.s.size();
        L.secs.push_back({ { x, ptop, w, pbot - ptop }, s.title });
        float cx = x + 12.0f;
        std::vector<const Ctl *> kn, bt;
        bool faders = false;
        for (auto &c : s.c) {
            if (c.k == FADER) {
                faders = true;
                Item it{ Item::IFADER, c.p };
                it.cx = cx + FW * grow * 0.5f;
                const float half = juce::jmin(FW * grow * 0.5f, jp_parts::CAP_W * CAPS * 0.5f);   /* (the cap with its shadow) */
                it.r = { it.cx - half, FADER_Y - 26.0f, half * 2.0f, FADER_LEN + 74.0f };
                L.items.push_back(it);
                L.texts.push_back({ { it.cx, FADER_Y + FADER_LEN + 56.0f }, c.label, 15.0f, FW * grow });
                cx += FW * grow;
            } else if (c.k == KNOB) kn.push_back(&c);
            else bt.push_back(&c);
        }
        (void)faders;
        if (!kn.empty()) {
            int cols = juce::jmin(s.cols, (int)kn.size()), rows = ((int)kn.size() + cols - 1) / cols;
            /* the knobs as large as their cell allows (on a 7" screen a finger needs ~1 cm): the rows spread over the
             * whole height, the columns over the section's width */
            const float ktop = s.keysTop && !bt.empty() ? top + 60.0f : top;
            float kw = KW * grow, cellH = (bottom - ktop) / (float)rows;
            float d = juce::jlimit(50.0f, kn.size() == 1 ? 120.0f : 104.0f, juce::jmin(kw * (kn.size() == 1 ? 0.95f : 0.82f), (cellH - 26.0f) / 1.22f));
            float y0 = ktop + (cellH - (d + 26.0f + 15.0f)) * 0.5f;
            for (size_t i = 0; i < kn.size(); i++) {
                int col = (int)i % cols, row = (int)i / cols;
                int inRow = row == rows - 1 ? (int)kn.size() - row * cols : cols;
                float rowX = cx + (float)(cols - inRow) * kw * 0.5f;
                float kx = rowX + kw * ((float)col + 0.5f), ky = y0 + cellH * (float)row + 26.0f + d * 0.5f;
                Item it{ Item::IKNOB, kn[i]->p };
                it.d = d;
                it.r = Rectangle<float>(d + 4.0f, d + 4.0f).withCentre({ kx, ky });
                L.items.push_back(it);
                L.texts.push_back({ { kx, ky - d * 0.5f - 18.0f }, kn[i]->label, 12.5f, kw - 6.0f });
            }
            cx += (float)cols * kw;
        }
        if (!bt.empty() && s.keysTop && !kn.empty()) {   /* a row of keys under the title (a choice of up to four: a key each), the knobs below */
            std::vector<Item> row;
            for (auto *c : bt) {
                if (c->k == RADIO && steps(c->p) <= 4) {
                    for (int k = 0; k < steps(c->p); k++) {
                        Item it{ Item::IRADIO, c->p, k };
                        it.label = vtext(c->p, lo(c->p) + k);
                        row.push_back(it);
                    }
                    continue;
                }
                Item it{ c->k == TOGGLE ? Item::ITOGGLE : c->k == PRESS ? Item::IPRESS : Item::ICYCLE, c->p };
                it.label = c->label;
                row.push_back(it);
            }
            float n = (float)row.size(), room = w - 24.0f;
            float bw = juce::jmin(BCOL + 20.0f, (room - 8.0f * (n - 1.0f)) / n), total = bw * n + 8.0f * (n - 1.0f);
            float bx = x + (w - total) * 0.5f, by = top - 8.0f;
            for (auto &it : row) {
                it.r = { bx, by, bw, 56.0f };
                L.items.push_back(it);
                bx += bw + 8.0f;
            }
        } else if (!bt.empty()) {
            float bw = flexWidth(s) == 0 ? juce::jmin(w - 28.0f, 220.0f) : BCOL - 6.0f;
            float bx = bt.size() == s.c.size() ? x + (w - bw) * 0.5f : (cx + x + w - bw) * 0.5f;
            int cells = 0;
            float extra = 0;
            for (size_t i = 0; i < bt.size(); i++) {
                bool radio = bt[i]->k == RADIO && steps(bt[i]->p) <= 5;
                cells += radio ? steps(bt[i]->p) : 1;
                if (radio && s.c.size() > 1) extra += GROUP_LABEL;
                if (i) extra += GROUP_GAP;
            }
            float pitch = juce::jmin(cells <= 2 ? 130.0f : CELL_H + 24.0f, (bottom - top - extra) / (float)juce::jmax(1, cells));
            float by = top + (bottom - top - (pitch * (float)cells + extra)) * 0.5f;
            bool first = true;
            for (auto *c : bt) {
                if (!first) by += GROUP_GAP;
                first = false;
                bool radio = c->k == RADIO && steps(c->p) <= 5;
                if (radio && s.c.size() > 1) { L.texts.push_back({ { bx + bw * 0.5f, by + 6.0f }, c->label, 11.0f, bw }); by += GROUP_LABEL; }
                if (radio) {
                    for (int k = 0; k < steps(c->p); k++) {
                        Item it{ Item::IRADIO, c->p, k };
                        it.label = vtext(c->p, lo(c->p) + k);
                        it.r = { bx, by, bw, pitch - 4.0f };
                        L.items.push_back(it);
                        by += pitch;
                    }
                    continue;
                }
                Item it{ c->k == TOGGLE ? Item::ITOGGLE : c->k == PRESS ? Item::IPRESS : Item::ICYCLE, c->p };
                it.label = c->label;
                it.r = { bx, by, bw, pitch - 4.0f };
                L.items.push_back(it);
                by += pitch;
            }
        }
        x += w + gap;
    }
    return L;
}

/* --------------------------------------------------------------------------------- the looks --- */
float posOf(int p) { return (float)(val(p) - lo(p)) / (float)juce::jmax(1, hi(p) - lo(p)); }
float faderY(const Item &it) { return FADER_Y + FADER_LEN * (1.0f - posOf(it.p)); }

/* the rendered key (96 x 72 units, its well 58.5 x 34.5 in the middle) at any size: the corners as they are, the rest stretched */
void keyPart(juce::Graphics &g, Rectangle<float> well, juce::uint32 seed)
{
    static const char *name[3] = { "key0_png", "key1_png", "key2_png" };
    int n = 0;
    const char *d = BinaryData::getNamedResource(name[(seed / 5u) % 3u], n);
    auto im = juce::ImageCache::getFromMemory(d, n);
    const float px = (float)im.getWidth() / 96.0f, sc = 1.1f, mx = 18.75f, e = 30.0f;
    auto r = well.expanded(mx * sc);
    const float sx[4] = { 0, e, 96.0f - e, 96.0f }, sy[4] = { 0, e, 72.0f - e, 72.0f };
    const float tx[4] = { r.getX(), r.getX() + e * sc, r.getRight() - e * sc, r.getRight() },
                ty[4] = { r.getY(), r.getY() + e * sc, r.getBottom() - e * sc, r.getBottom() };
    /* (put together in one picture at the screen's own pixels: no seams) */
    juce::Image out(juce::Image::ARGB, (int)std::lround(r.getWidth() * S * 2), (int)std::lround(r.getHeight() * S * 2), true);
    {
        juce::Graphics o(out);
        o.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        auto R = [](float v) { return (int)std::lround(v); };
        for (int y = 0; y < 3; y++)
            for (int x = 0; x < 3; x++) {
                const int ax = R(sx[x] * px), bx = R(sx[x + 1] * px), ay = R(sy[y] * px), by = juce::jmin(im.getHeight(), R(sy[y + 1] * px));
                const int cx = R((tx[x] - r.getX()) * S * 2), dx = R((tx[x + 1] - r.getX()) * S * 2), cy = R((ty[y] - r.getY()) * S * 2), dy = R((ty[y + 1] - r.getY()) * S * 2);
                o.drawImage(im, cx, cy, dx - cx, dy - cy, ax, ay, bx - ax, by - ay);
            }
    }
    juce::Graphics::ScopedSaveState ss(g);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.setOpacity(1.0f);
    g.drawImage(out, r, juce::RectanglePlacement::stretchToFit);
}

/* a rubber key (the VST's, larger), its words on it; lit: its red LED in the corner. sub: a cycling key's name, small,
 * over its value */
void key(juce::Graphics &g, Rectangle<float> r, bool lit, const juce::String &words, juce::uint32 seed, const juce::String &sub = {})
{
    auto k = r.reduced(6.0f, 6.0f);
    keyPart(g, k, seed);
    const bool narrow = k.getWidth() < 100.0f;
    jp_parts::led(g, { k.getX() + (narrow ? 11.5f : 14.0f), k.getY() + (narrow ? 11.5f : 14.0f) }, narrow ? 3.8f : 4.6f, lit ? 1.0f : 0.0f, 17.0f);
    auto area = k.reduced(8.0f, 4.0f);
    float th = juce::jmin(16.0f, k.getHeight() * (sub.isEmpty() ? 0.38f : 0.32f));
    auto f = headFont(th);
    while (th > 8.0f && juce::GlyphArrangement::getStringWidth(f, words) > area.getWidth() - (narrow ? 4.0f : 26.0f)) f = headFont(th -= 0.5f);
    float cy = k.getCentreY() + (narrow ? 5.0f : 0.0f);
    if (sub.isNotEmpty()) {
        g.setColour(jp_theme::TITLE.withAlpha(0.95f));
        text(g, sub, { k.getCentreX(), k.getY() + k.getHeight() * 0.28f }, printFont(10.5f), area.getWidth() - 20.0f);
        cy = k.getY() + k.getHeight() * 0.64f;
    }
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    text(g, words, { k.getCentreX() + 0.6f, cy + 0.8f }, f);
    g.setColour(jp_theme::PRINT);
    text(g, words, { k.getCentreX(), cy }, f);
}

/* the knob, whole: its flutes turn with it, the light stays (the panel's is about 66 units wide: its pointer grows with it) */
void knob(juce::Graphics &g, const Item &it, float pos)
{
    const float k = it.d / 66.0f;
    juce::Graphics::ScopedSaveState ss(g);
    g.addTransform(juce::AffineTransform::scale(k).translated(it.r.getCentreX(), it.r.getCentreY()));
    jp_parts::knob(g, {}, 66.0f, seedOf(it.p, 1), (-0.75f + 1.5f * pos) * juce::MathConstants<float>::pi);
}

void drawItem(juce::Graphics &g, const Item &it)
{
    switch (it.k) {
    case Item::IKNOB: knob(g, it, posOf(it.p)); break;
    case Item::IFADER: {
        const float y = faderY(it);
        /* (its shadow runs out before the control's own picture ends: no edge) */
        auto r = Rectangle<float>(jp_parts::CAP_W * CAPS, jp_parts::CAP_H * CAPS).withCentre({ it.cx, y });
        const float q = S * 2.0f, room = 11.0f;
        juce::Image im(juce::Image::ARGB, (int)std::ceil(r.getWidth() * q), (int)std::ceil(r.getHeight() * q), true);
        {
            juce::Graphics o(im);
            o.addTransform(juce::AffineTransform::scale(q).translated(-r.getX() * q, -r.getY() * q));
            jp_parts::cap(o, { it.cx, y }, seedOf(it.p, 2), CAPS);
        }
        const float cx0 = it.cx - 28.0f * CAPS, cx1 = it.cx + 28.0f * CAPS;   /* (the cap itself stays whole) */
        for (int px = 0; px < im.getWidth(); px++) {
            const float x = r.getX() + ((float)px + 0.5f) / q, d = juce::jmin(x - it.r.getX(), it.r.getRight() - x);
            const float a = x > cx0 && x < cx1 ? 1.0f : juce::jlimit(0.0f, 1.0f, d / room);
            if (a < 1.0f) for (int py = 0; py < im.getHeight(); py++) im.multiplyAlphaAt(px, py, a);
        }
        g.setOpacity(1.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(im, r, juce::RectanglePlacement::stretchToFit);
        break;
    }
    case Item::ITOGGLE: key(g, it.r, val(it.p) > 0, it.label, seedOf(it.p, 3)); break;
    case Item::IPRESS: key(g, it.r, val(it.p) > 0, it.label, seedOf(it.p, 3)); break;
    case Item::IRADIO: key(g, it.r, val(it.p) - lo(it.p) == it.choice, it.label, seedOf(it.p, it.choice)); break;
    case Item::ICYCLE: key(g, it.r, false, vtext(it.p, val(it.p)), seedOf(it.p, 5), it.label); break;
    }
}

/* the background without the room's light (each piece gets it after its control: see piece) */
juce::Image backgroundRaw(const Layout &L, int pageNo)
{
    std::vector<jp_art::Zone> zones;
    for (auto &s : L.secs) zones.push_back({ s.r, 7.0f, jp_theme::BOX, 0.8f });
    std::vector<Rectangle<float>> wear = { L.secs.front().r.reduced(30.0f) };
    std::vector<jp_art::Print> prints = { { { 5.0f + 40.0f * (float)pageNo, H - 14.0f }, 7.0f, 0.4f, 11u + (juce::uint32)pageNo } };
    auto coat = jp_art::paint((int)std::ceil(W), (int)std::ceil(H), S, jp_theme::BODY, 0x8080u + (juce::uint32)pageNo,
                              jp_art::LAMP, wear, prints, nullptr, 0.85f, 0.35f, {}, &zones);
    juce::Image bg(juce::Image::ARGB, TW, TH, true);
    juce::Graphics g(bg);
    g.drawImage(coat, Rectangle<float>(0, 0, (float)coat.getWidth(), (float)coat.getHeight()));
    g.addTransform(juce::AffineTransform::scale(S));
    for (auto &s : L.secs) {             /* the title, brass, centred over the box; a fine brass line under it */
        g.setColour(jp_theme::TITLE);
        text(g, s.title, { s.r.getCentreX(), s.r.getY() + 16.0f }, headFont(15.0f), s.r.getWidth() - 16.0f);
        g.setColour(jp_theme::TITLE.withAlpha(0.45f));
        g.fillRect(s.r.getX() + 12.0f, s.r.getY() + 28.0f, s.r.getWidth() - 24.0f, 1.0f);
    }
    for (auto &t : L.texts) { g.setColour(jp_theme::PRINT); text(g, t.s, t.c, printFont(t.h), t.room); }
    for (auto &it : L.items) {
        if (it.k == Item::IKNOB) {       /* its printed scale (the knob is the control's) */
            const float R = it.d * 0.5f;
            g.setColour(jp_theme::SCALE.withAlpha(0.75f));
            for (int k = 0; k <= 10; k++) {
                const float a = (-0.75f + 0.15f * (float)k) * juce::MathConstants<float>::pi, sx = std::sin(a), sy = -std::cos(a);
                const float r0 = R + 4.0f, r1 = R + (k % 5 ? 6.5f : 8.0f);
                g.drawLine(it.r.getCentreX() + sx * r0, it.r.getCentreY() + sy * r0, it.r.getCentreX() + sx * r1, it.r.getCentreY() + sy * r1, 1.2f);
            }
        } else if (it.k == Item::IFADER) {
            jp_parts::slot(g, { it.cx - 5.5f, FADER_Y - 6.0f, 11.0f, FADER_LEN + 12.0f });
            g.setColour(jp_theme::SCALE.withAlpha(0.7f));
            for (int k = 0; k <= 10; k++)
                g.fillRect(it.cx - 20.0f, FADER_Y + FADER_LEN * (float)k / 10.0f - 0.5f, k % 5 ? 6.0f : 9.0f, 1.0f);
        }
    }
    {                                    /* a little dust, a hair, never across a name */
        std::vector<Rectangle<float>> feet, print;
        for (auto &it : L.items) { feet.push_back(it.r); print.push_back(it.r); }
        for (auto &t : L.texts) print.push_back(Rectangle<float>(120.0f, 24.0f).withCentre(t.c));
        for (auto &z : L.secs) print.push_back(z.r.withHeight(32.0f));
        jp_parts::dust(g, { 6, 6, W - 12, H - 12 }, feet, 0x5ED1u + 977u * (juce::uint32)pageNo, print);
    }
    g.setColour(jp_theme::BRAND);
    g.setFont(headFont(13.0f));
    g.drawText("YR-1998", Rectangle<float>(16.0f, H - 22.0f, 200.0f, 16.0f), juce::Justification::centredLeft);
    auto tag = juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    if (tag.isValid()) {
        float th = 13.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
        g.setOpacity(0.9f);
        g.drawImage(tag, Rectangle<float>(W - 14.0f - tw, H - 20.0f, tw, th), juce::RectanglePlacement::centred);
    }
    return bg;
}
void light(juce::Graphics &g) { jp_art::roomLight(g, { 0, 0, W, H }, jp_art::LAMP); }
juce::Image background(const juce::Image &raw, const Layout &L)
{
    juce::Image bg = raw.createCopy();
    juce::Graphics g(bg);
    g.addTransform(juce::AffineTransform::scale(S));
    for (auto &it : L.items) if (it.k == Item::IKNOB) drawItem(g, it);   /* (their shadow reaches past the control's own picture) */
    light(g);
    return bg;
}

/* ---------------------------------------------------------------------------- cutting a page up --- */
Rectangle<int> toMpc(Rectangle<float> r)
{
    int x0 = juce::jlimit(0, TW, (int)std::lround(r.getX() * S)), y0 = juce::jlimit(0, TH, (int)std::lround(r.getY() * S));
    int x1 = juce::jlimit(0, TW, (int)std::lround(r.getRight() * S)), y1 = juce::jlimit(0, TH, (int)std::lround(r.getBottom() * S));
    return { x0, y0, x1 - x0, y1 - y0 };
}
juce::Image piece(const juce::Image &raw, const Item &it, Rectangle<int> R)
{
    juce::Image im(juce::Image::ARGB, R.getWidth(), R.getHeight(), true);
    juce::Graphics g(im);
    g.drawImageAt(raw.getClippedImage(R), 0, 0);
    g.reduceClipRegion(0, 0, R.getWidth(), R.getHeight());
    g.addTransform(juce::AffineTransform::scale(S).translated((float)-R.getX(), (float)-R.getY()));
    drawItem(g, it);
    light(g);
    return im;
}
bool writePng(const juce::Image &img, const juce::File &f)
{
    f.deleteFile();
    juce::FileOutputStream out(f);
    return out.openedOk() && juce::PNGImageFormat().writeImageToStream(img, out);
}
juce::var rectVar(Rectangle<int> r) { return juce::Array<juce::var>{ r.getX(), r.getY(), r.getWidth(), r.getHeight() }; }
int framesOf(int p, int h)
{
    int most = juce::jmax(2, juce::jmin(128, 9800 / juce::jmax(1, h)));
    return juce::jmin(steps(p), most);
}

juce::var cutPage(const Page &pg, int pageNo, const juce::File &dir)
{
    Layout L = layout(pg);
    juce::String name = juce::String(pg.name).toLowerCase();
    juce::Image raw = backgroundRaw(L, pageNo);
    int n = 0;
    auto save = [&](const juce::Image &img, const juce::String &what) {
        juce::String f = name + "_" + juce::String(n++).paddedLeft('0', 3) + "_" + what + ".png";
        writePng(img, dir.getChildFile(f));
        return f;
    };
    juce::String bgName = name + "_panel.png";
    writePng(background(raw, L), dir.getChildFile(bgName));
    juce::Array<juce::var> list;
    std::vector<bool> radioDone(L.items.size(), false);
    for (size_t i = 0; i < L.items.size(); i++) {
        auto it = L.items[i];
        int p = it.p, mpc = mpcIndex(p);
        int keep = val(p);
        auto *o = new juce::DynamicObject();
        o->setProperty("mpc", mpc);
        juce::Array<juce::var> names;
        if (listed(p))
            for (int v = lo(p); v <= hi(p); v++) names.add(vtext(p, v));
        o->setProperty("names", names);
        auto R = toMpc(it.r);
        if (it.k == Item::IKNOB || it.k == Item::IFADER) {
            int frames = framesOf(p, R.getHeight());
            juce::Image strip(juce::Image::ARGB, R.getWidth(), R.getHeight() * frames, true);
            {
                juce::Graphics g(strip);
                for (int f = 0; f < frames; f++) {
                    float t = (float)f / (float)(frames - 1);
                    val(p) = lo(p) + (int)std::lround(t * (float)(hi(p) - lo(p)));
                    g.drawImageAt(piece(raw, it, R), 0, f * R.getHeight());
                }
            }
            o->setProperty("kind", "knob");
            o->setProperty("fader", it.k == Item::IFADER);
            o->setProperty("bipolar", bipolar(p));
            o->setProperty("steps", listed(p) ? steps(p) : 128);
            o->setProperty("frames", frames);
            o->setProperty("rect", rectVar(R));
            o->setProperty("strip", save(strip, (it.k == Item::IFADER ? "fader_p" : "knob_p") + juce::String(mpc)));
        } else if (it.k == Item::IRADIO) {
            if (radioDone[i]) { delete o; continue; }
            o->setProperty("kind", "leds");
            o->setProperty("steps", steps(p));
            juce::Array<juce::var> rows;
            for (size_t j = i; j < L.items.size(); j++) {
                auto &jt = L.items[j];
                if (jt.k != Item::IRADIO || jt.p != p) continue;
                radioDone[j] = true;
                auto RJ = toMpc(jt.r);
                auto *ro = new juce::DynamicObject();
                ro->setProperty("rect", rectVar(RJ));
                val(p) = lo(p) + jt.choice;
                ro->setProperty("on", save(piece(raw, jt, RJ), "radio_p" + juce::String(mpc) + "_" + juce::String(jt.choice) + "_on"));
                val(p) = lo(p) + (jt.choice + 1) % steps(p);
                ro->setProperty("off", save(piece(raw, jt, RJ), "radio_p" + juce::String(mpc) + "_" + juce::String(jt.choice) + "_off"));
                rows.add(juce::var(ro));
            }
            o->setProperty("rows", rows);
        } else {
            int st = it.k == Item::ICYCLE ? steps(p) : 2;
            o->setProperty("kind", "button");
            o->setProperty("steps", st);
            o->setProperty("rect", rectVar(R));
            juce::Array<juce::var> rs;
            for (int v = 0; v < st; v++) {
                val(p) = lo(p) + v;
                auto *ro = new juce::DynamicObject();
                ro->setProperty("a", v);
                ro->setProperty("b", v);
                ro->setProperty("next", (v + 1) % st);
                ro->setProperty("image", save(piece(raw, it, R), "button_p" + juce::String(mpc) + "_" + juce::String(v)));
                rs.add(juce::var(ro));
            }
            o->setProperty("ranges", rs);
        }
        val(p) = keep;
        list.add(juce::var(o));
    }
    auto *po = new juce::DynamicObject();
    po->setProperty("name", juce::String(pg.name));
    po->setProperty("key", pg.key);
    po->setProperty("sub", pg.sub);
    po->setProperty("background", bgName);
    po->setProperty("controls", list);
    juce::Array<juce::var> q;
    for (auto &grp : pg.q) {
        juce::Array<juce::var> gi;
        for (int p : grp) gi.add(p == -1 ? -1 : mpcIndex(p));
        q.add(gi);
    }
    po->setProperty("qlinks", q);
    std::printf("%-6s %d controls, %d pictures\n", pg.name, list.size(), n + 1);
    return juce::var(po);
}

void drawKeys(juce::Graphics &g, const Page &pg, float y)
{
    g.setColour(Colour(0xff0b0b0c)); g.fillRect(0.0f, y, (float)TW, 72.0f);
    float kw = (float)TW / 6.0f;
    for (int k = 0; k < 6; k++) {
        if (juce::String(KEYS[k]).isEmpty()) continue;
        Rectangle<float> r(kw * (float)k + 6, y + 10, kw - 12, 52);
        bool on = k == pg.key;
        g.setColour(on ? jp_theme::TITLE : Colour(0xff26272b)); g.fillRoundedRectangle(r, 6.0f);
        juce::String t = on && pg.sub ? SUBS[k] : KEYS[k];
        g.setColour(on ? Colour(0xff1a1205) : Colour(0xffc9cacc)); g.setFont(headFont(20.0f));
        g.drawText(t, r.withTrimmedBottom(14), juce::Justification::centred);
        if (juce::String(SUBS[k]).isNotEmpty()) {
            juce::String alt = juce::String::fromUTF8("2\xc3\x97: ") + (on && pg.sub ? KEYS[k] : SUBS[k]);
            g.setColour(on ? Colour(0xff4a3a0a) : Colour(0xff8c8e92)); g.setFont(printFont(12.0f));
            g.drawText(alt, r.withTrimmedTop(30), juce::Justification::centred);
        }
    }
}
} // namespace

int main(int argc, char **argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: yr1998_skin_render <out folder> [--preview] [factory sound]\n");
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI init;
    tfLabel = juce::Typeface::createSystemTypefaceFor(BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    tfTitle = juce::Typeface::createSystemTypefaceFor(BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    dir.createDirectory();
    bool preview = argc > 2 && juce::String(argv[2]) == "--preview";
    int prog = argc > (preview ? 3 : 2) ? atoi(argv[preview ? 3 : 2]) : 1;
    float v[JP_NPARAM];
    jp_preset_values(juce::jlimit(0, JP_NPRESETS - 1, prog), v);
    for (int p = 0; p < JP_NPARAM; p++) V[p] = knobKind(p) ? juce::jlimit(0, 127, (int)std::lround(v[p] * 127.0f)) : (int)std::lround(v[p]);
    V[P_VOICES] = 2;
    V[P_TUNE] = 64;
    V[JP_NPARAM] = 0;
    auto all = pages();
    if (preview) {
        int i = 0;
        for (auto &pg : all) {
            Layout L = layout(pg);
            juce::Image img(juce::Image::ARGB, TW, TH + 72, true);
            juce::Graphics g(img);
            auto raw = backgroundRaw(L, i);
            {
                juce::Graphics r(raw);
                r.addTransform(juce::AffineTransform::scale(S));
                for (auto &it : L.items) drawItem(r, it);
                light(r);
            }
            g.drawImageAt(raw, 0, 0);
            drawKeys(g, pg, (float)TH);
            writePng(img, dir.getChildFile(juce::String(++i) + "-" + pg.name + ".png"));
        }
        return 0;
    }
    juce::Array<juce::var> list;
    int i = 0;
    for (auto &pg : all) list.add(cutPage(pg, i++, dir));
    auto *root = new juce::DynamicObject();
    root->setProperty("pages", list);
    juce::Array<juce::var> prog16;
    for (int p : std::initializer_list<int>{ P_F_CUT, P_F_RES, P_F_ENV, P_F_KEY, P_O1_C1, P_O1_C2, P_BALANCE, P_XMOD,
                                             P_F_A, P_F_D, P_A_A, P_A_R, P_L1_RATE, P_F_LFO1, P_DLY_LEVEL, P_VOLUME })
        prog16.add(mpcIndex(p));
    root->setProperty("program", prog16);
    dir.getChildFile("manifest.json").replaceWithText(juce::JSON::toString(juce::var(root)));
    return 0;
}
