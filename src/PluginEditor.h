/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* JP8888's face: a rack front laid out as the JP-8080's (2720 x 1560 units, scaled to the window) - the sections as
 * dark boxes on the lacquered body, in the colours of src/Theme.h. Four rows: the name and the EFFECTS; LFO 1, OSC 1,
 * OSC 2, FILTER (cutoff and resonance on faders), AMP; MODULATION (LFO 2), PORTAMENTO, OSC COMMON and the three
 * envelopes on faders; CONTROL, VOLUME, the PATCH section (the display, VALUE, the patch keys) and the ARPEGGIATOR.
 * A knob, a fader or a key for each function - no menus.
 *
 * STUDIO swaps the panel for the studio view: every parameter on one screen of glass and light, with the waves, the
 * filter and the envelopes as curves to drag, at the same size. A section's name: click it (a magnifier shows under the mouse), it comes
 * up as large as the window allows, sharp and playable; the X, ESC, a click beside it or on its name again: back.
 *
 * Every knob: drag (Shift: fine), double-click (its default), the wheel; right-click: the host's own menu for it
 * (MIDI learn, automation). The VALUE dial steps the parameter touched last (or the patch). */
#pragma once
#include "PluginProcessor.h"
#include "SwtdHelp.h"
#include "TipsText.h"
#include "ManualText.h"
#include "SectionZoom.h"
#include "SwtdWelcome.h"
#include "Art.h"
#include <thread>
#include <atomic>
#include <functional>

juce::String jpValueText(int i, float v);

namespace jp_ui {

struct Fonts {
    juce::Typeface::Ptr label, title, ui, mono;
    static Fonts &get();
    static void release();
    juce::Font print(float h) const;       /* the panel's print */
    juce::Font heading(float h) const;     /* the sections' names */
    juce::Font text(float h) const;        /* the popups */
};

void releasePanelImages();
struct UiResources { UiResources() = default; ~UiResources(); };

class Shell;

/* a control: the parameter it moves is asked for when it is used (LFO 2's DEPTH: the destination chosen) */
class Control : public juce::Component
{
public:
    Control(Shell &s, std::function<int()> target, juce::String label);
    int index() const { return target(); }
    float value() const;
    float norm() const;
    void setValue(float v);
    void setNorm(float f);
    void begin();
    void end();
    bool changed();
    void resetToDefault();
    juce::String label;
    std::function<int()> target;
protected:
    bool hostMenu(const juce::MouseEvent &e);
    bool menuClick = false;
    Shell &shell;
    float drawn = -100.0f;
    int drawnIndex = -2;
};

/* a knob (a choice: it clicks from one to the next) */
class Knob : public Control
{
public:
    Knob(Shell &s, std::function<int()> t, juce::String label, float d);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override { return getLocalBounds().getCentre().getDistanceFrom({ x, y }) < (int)(diameter * 0.5f) + 8; }
    float diameter;
private:
    float startV = 0;
    juce::uint32 seed;
};

/* the VALUE dial: endless, it steps */
class DataKnob : public juce::Component
{
public:
    DataKnob(Shell &s, float d) : shell(s), diameter(d) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override { return getLocalBounds().getCentre().getDistanceFrom({ x, y }) < (int)(diameter * 0.5f) + 8; }
    int clicks = 1;                          /* (twelve pictures a turn) */
private:
    Shell &shell;
    float diameter, acc = 0, lastY = 0;
    void step(int d, bool fine);
};

/* a rubber key with its red LED above it */
class Button : public juce::Component
{
public:
    explicit Button(juce::String name) : name(std::move(name)), seed((juce::uint32)this->name.hashCode()) {}
    std::function<void()> onPress;
    std::function<float()> lit;              /* 0..1 */
    std::function<int()> param;              /* for the host's menu on a right-click (-1: none) */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    bool hitTest(int x, int y) override { return std::abs(x - getWidth() / 2) < 32 && y > getHeight() / 2 - 34 && y < getHeight() / 2 + 26; }
    bool refresh();
    juce::String name;
    bool down = false;
    float shown = -1;
    juce::uint32 seed;
    static constexpr float KW = 54.0f, KH = 30.0f, LED_DY = -27.0f, KEY_DY = 6.0f;
};

/* a column of LEDs with their names printed beside them: a choice (click a name; the key above steps) */
class LedList : public Control
{
public:
    LedList(Shell &s, int p, juce::StringArray n, float row) : Control(s, [p] { return p; }, {}), names(std::move(n)), rowH(row) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::StringArray names;
    float rowH;
    static constexpr float PAD = 16.0f;      /* (room round the rows for the LEDs' glow) */
    static constexpr float PRINT = 22.5f;    /* (the names: readable on a 1080p screen too) */
};

/* the display: two lines of twenty characters, a VFD */
class Vfd : public juce::Component
{
public:
    explicit Vfd(Shell &s) : shell(s) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool refresh();
    static constexpr int COLS = 20;
private:
    Shell &shell;
    juce::String lines[2], shownLines[2];
};

class PanelView : public juce::Component
{
public:
    static juce::Rectangle<float> phoneArea() { return { 2268.0f, 1502.0f, 116.0f, 28.0f }; }   /* PHONE, on the line along the bottom (the ? beside it) */
    std::unique_ptr<juce::Component> phone;   /* PHONE: the phone remote's QR code */
    explicit PanelView(Shell &s);
    ~PanelView() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;
    std::vector<jp_art::Zone> zones() const;
    void renderFaceNow(float scale);
    float width() const { return W; }
    float height() const { return H; }
    std::vector<szoom::Section> zoomSections() const;
    juce::Rectangle<float> sectionArea(const juce::String &name) const;
    void tick();
    /* the panel's print and parts as rectangles, for the overlap check (tools/render/ui_test) */
    struct Box { juce::Rectangle<float> r; juce::String what; int kind; };     /* kind 0: print, 1: a part, 2: a frame */
    std::vector<Box> boxes() const;
    Vfd vfd;
    std::vector<Control *> controls;
    std::vector<Button *> buttons;
    szoom::Sharp sharp;
    static constexpr float W = 2720.0f, H = 1560.0f;
private:
    Shell &shell;
    std::vector<std::unique_ptr<juce::Component>> owned;
    struct Text { juce::Point<float> at; juce::String s; float size; int just; juce::Colour c; bool bold; float kern; };
    juce::Font panelPrint(const Text &t) const;   /* (its font: larger on the panel, fitted to its neighbours and its box) */
    std::vector<Text> texts;
    struct Frame { juce::Rectangle<float> r; int kind; };    /* 0: a section's box, 2: the display's window */
    std::vector<Frame> frames;
    struct Dots { juce::Point<float> c; float r; int steps; bool centre; };
    std::vector<Dots> dots;
    struct Line { juce::Line<float> l; float w; juce::Colour c; };
    std::vector<Line> lines;
    struct Section { juce::Rectangle<float> r, title; juce::String name; };
    std::vector<Section> sections;
    juce::Point<float> plaque;
    juce::Image face, tag;
    float faceScale = 0;
    std::thread upgrader;
    std::atomic<bool> abortUpgrade{ false };
    std::atomic<juce::Image *> upgraded{ nullptr };
    float upgradedScale = 0;
    void takeUpgrade();
    bool upgrading = false;
    void place(juce::Component *c, juce::Rectangle<int> r) { c->setBounds(r); }
    Knob *knob(std::function<int()> t, const juce::String &label, float x, float y, float d, bool centreDot = false, int steps = 0);
    Button *button(const juce::String &name, float x, float y, const juce::String &label, std::function<void()> press,
                   std::function<float()> lit, float labelSize = 22.5f);
    LedList *leds(int p, juce::StringArray names, float x, float y, float w, float row);
    class PFader *fader(int p, const juce::String &label, float x, float y, float h);
    void group(const juce::String &name, float x0, float x1, float y);
    std::vector<juce::Rectangle<float>> slots;
    void text(float x, float y, juce::String s, float size, juce::Colour c, int just = 1, bool bold = false, float kern = 0.02f)
    { texts.push_back({ { x, y }, std::move(s), size, just, c, bold, kern }); }
    void section(juce::Rectangle<float> r, const juce::String &name);
    void build();
    void composeFace(float s);
    void startUpgrade(float s);
    void paintFace(juce::Graphics &, const juce::Image &coat, juce::Rectangle<float> coatArea);
};

/* ---------------------------------------------------------------- the fader page (as on JD-NEIN and SCHULTZ) --- */
class PFader : public Control
{
public:
    PFader(Shell &s, std::function<int()> t, juce::String l) : Control(s, std::move(t), std::move(l)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Rectangle<float> track() const { return { (float)getWidth() * 0.5f - 2.5f, PADY * capScale, 5.0f, (float)getHeight() - 2.0f * PADY * capScale }; }
    /* the cap's way: from top, h long, its middle at x (the component is larger: the cap's shadow ends inside it) */
    juce::Rectangle<int> boundsFor(float x, float top, float h) const
    {
        const float w = PADX * capScale, p = PADY * capScale;
        return { (int)std::lround(x - w), (int)std::lround(top - p), (int)std::lround(2.0f * w), (int)std::lround(h + 2.0f * p) };
    }
    static constexpr float PADX = 54.0f, PADY = 46.0f;
    bool hitTest(int x, int y) override
    {
        auto t = track();
        return std::abs((float)x - t.getCentreX()) <= 28.0f * capScale && (float)y >= t.getY() - 18.0f * capScale && (float)y <= t.getBottom() + 18.0f * capScale;
    }
    float capScale = 1.0f;                   /* (the panel's faders: the JP's big caps) */
private:
    float startV = 0;
};

/* --------------------------------------------------------------------------------- STUDIO VIEW --- */
/* a knob with its light running round it; its name can follow the wave chosen */
class SKnob : public Control
{
public:
    SKnob(Shell &s, std::function<int()> t, juce::String label, juce::Colour c, float d);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu()) resetToDefault(); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool hitTest(int x, int y) override;
    juce::Colour colour;
    float diameter;
    std::function<juce::String()> shownName;
private:
    float startV = 0;
};
/* a fader of light */
class SFader : public Control
{
public:
    SFader(Shell &s, std::function<int()> t, juce::String label, juce::Colour c) : Control(s, std::move(t), std::move(label)), colour(c) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu()) resetToDefault(); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Colour colour;
private:
    juce::Rectangle<float> track() const;
    float startV = 0;
};
/* a row of choices (one name: a switch) */
class SChoice : public Control
{
public:
    SChoice(Shell &s, std::function<int()> t, juce::String label, juce::StringArray n, juce::Colour c) : Control(s, std::move(t), std::move(label)), names(std::move(n)), colour(c) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::StringArray names;
    juce::Colour colour;
};
/* a long list: a click opens it, the wheel steps */
class SSelect : public Control
{
public:
    SSelect(Shell &s, std::function<int()> t, juce::String label, juce::Colour c) : Control(s, std::move(t), std::move(label)), colour(c) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Colour colour;
};
/* the graphs: drawn again when their signature changes */
class Graph : public juce::Component
{
public:
    explicit Graph(Shell &s) : shell(s) {}
    virtual juce::String signature() const = 0;
    void tick() { auto n = signature(); if (n != sig) { sig = n; repaint(); } }
    void mouseExit(const juce::MouseEvent &) override { if (hover >= 0) { hover = -1; repaint(); } }
protected:
    Shell &shell;
    juce::String sig;
    int hover = -1, drag = -1;
    std::vector<int> held;                   /* (the parameters whose gesture is open) */
    void hold(std::initializer_list<int> ps);
    void release();
    void move(int p, float v);
};
class StudioView : public juce::Component
{
public:
    explicit StudioView(Shell &s);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void tick();
    std::vector<Control *> controls;
    juce::Rectangle<int> patchArea() const { return patchBox.toNearestInt(); }
private:
    Shell &shell;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<Graph *> graphs;
    std::vector<juce::Component *> live;     /* (drawn every tick: the signal, the lamps) */
    struct Card { juce::Rectangle<float> r; juce::String title, code; juce::Colour c; };
    std::vector<Card> cards;
    struct Label { juce::Rectangle<float> r; juce::String s; float size; juce::Colour c; int just; };
    std::vector<Label> labels;
    juce::Rectangle<float> patchBox;
    juce::Image backdrop;
    float backdropScale = 0;
    juce::String barSig;
    SKnob *knob(int p, const juce::String &label, float cx, float cy, float d, juce::Colour c);
    SFader *fader(int p, const juce::String &label, float cx, float y, float h, juce::Colour c);
    SChoice *choice(int p, const juce::String &label, juce::StringArray names, juce::Rectangle<float> r, juce::Colour c);
    SSelect *select(int p, const juce::String &label, juce::Rectangle<float> r, juce::Colour c);
    void button(const juce::String &text, juce::Rectangle<float> r, juce::Colour c, std::function<void()> f, std::function<bool()> lit = {});
    template <class T, class... A> T *graph(juce::Rectangle<float> r, A &&...a);
    void build();
    juce::String barSignature() const;
};

/* the whole window */
class Shell : public juce::Component, private juce::Timer
{
public:
    void refreshZoom();   /* Section zoom on / off (the ?): the sections' tabs shown or not */
    explicit Shell(JpProcessor &p);
    ~Shell() override;
    JpProcessor &proc;
    int layoutW() const { return (int)panel.width(); }
    int layoutH() const { return (int)panel.height(); }
    bool studioOpen() const { return proc.uiPalette.load() == 1; }
    void setStudio(bool open);
    std::function<void()> onLayout;

    int lfo2Dst = 0;         /* LFO 2's DEPTH: 0 pitch, 1 filter, 2 amp */
    int lfo2Target() const { return lfo2Dst == 0 ? P_L2_PITCH : lfo2Dst == 1 ? P_L2_FILTER : P_L2_AMP; }

    /* the display */
    int lastTouched = -1;
    juce::uint32 touchedAt = 0;
    juce::String message, message2;
    juce::uint32 messageAt = 0;
    void say(const juce::String &m, const juce::String &m2 = {}) { message = m; message2 = m2; messageAt = juce::Time::getMillisecondCounter(); }
    void touched(int index);
    /* knobs turned outside the window (MIDI controller, host automation) show up too */
    std::vector<float> seen;
    void watch();
    juce::String context(int index) const;
    void showHostMenu(int param);
    void choosePatch(juce::Component *near, juce::Rectangle<int> area = {});   /* area: in near's coordinates */
    void stepPatch(int d);
    void startWrite();
    void valueStep(int d, bool fine);
    juce::String programNumber(int prog) const;

    void resized() override;

    StudioView studio;
    PanelView panel;
    szoom::Driver zoom;
    std::unique_ptr<juce::TextEditor> nameEntry;
private:
    void timerCallback() override;
};

} // namespace jp_ui

class JpEditor : public juce::AudioProcessorEditor
{
public:
    explicit JpEditor(JpProcessor &);
    ~JpEditor() override;
    void placeHelp();
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0b0c)); }
    jp_ui::Shell &getShell() { return shell; }
    void fitLayout();
private:
    JpProcessor &proc;
    juce::SharedResourcePointer<jp_ui::UiResources> resources;
    jp_ui::Shell shell;
    bool ready = false;
    /* tooltips (the control under the mouse: its name and a short line) and Cmd/Ctrl-click a control: type its value */
    swtd::Tips tips { this, "yr-1998", kTips };
    swtd::ValueEntry values { this, tips };
    swtd::HelpButton help { "yr-1998" };   /* the ?: tooltips and Section zoom on / off */
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JpEditor)
};
