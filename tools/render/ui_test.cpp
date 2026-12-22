/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The panel's workings without a DAW: the window's size kept (closed and opened again, with the project); the section
 * zoom; the fader page; LFO 2's depth follows its destination key; the VALUE dial; COMPARE; a new patch keeps the
 * instrument's settings - and the panel checked for parts in each other's way (print on print, print on a knob or a key,
 * a part out of its section).        jp_ui_test                                                                       */
#include "../../src/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = (int)jp_ui::PanelView::W, H = (int)jp_ui::PanelView::H;
    juce::MemoryBlock state;
    {
        JpProcessor proc;
        proc.uiPalette.store(0);
        { JpEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        { JpEditor ed(proc); check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "opened again: the size it was left at (60 %)"); }
        { JpEditor ed(proc); ed.setSize(W / 2, H / 2); }
        check(std::abs(JpProcessor::lastScale() - 0.5f) < 0.01f, "closed: the size remembered for the next instance");
        proc.getStateInformation(state);
    }
    {   /* a project from 1.4 (no "laws"): its knobs turned to the new laws, once; a new one comes back as it was */
        JpProcessor one, two, three;
        one.param(P_A_A)->setValueNotifyingHost(0.5f);
        one.param(P_L1_RATE)->setValueNotifyingHost(0.4f);
        juce::MemoryBlock now, old;
        one.getStateInformation(now);
        two.setStateInformation(now.getData(), (int)now.getSize());
        check(std::abs(two.value(P_A_A) - 0.5f) < 1e-3f && std::abs(two.value(P_L1_RATE) - 0.4f) < 1e-3f, "a new project: the knobs as saved");
        auto xml = juce::AudioProcessor::getXmlFromBinary(now.getData(), (int)now.getSize());
        xml->removeAttribute("laws");
        juce::AudioProcessor::copyXmlToBinary(*xml, old);
        two.setStateInformation(old.getData(), (int)old.getSize());
        std::vector<float> want((size_t)JP_NPARAM);
        for (int i = 0; i < JP_NPARAM; i++) want[(size_t)i] = one.value(i);
        jp_upgrade_values(want.data());
        bool same = true;
        for (int i = 0; i < JP_NPARAM; i++) same = same && std::abs(two.value(i) - want[(size_t)i]) < 2e-3f;
        check(same && std::abs(two.value(P_A_A) - 0.5f) > 0.05f, "a project from 1.4: the knobs moved to the new laws");
        two.getStateInformation(now);
        three.setStateInformation(now.getData(), (int)now.getSize());
        check(std::abs(three.value(P_A_A) - two.value(P_A_A)) < 1e-3f, "saved again: moved only once");
    }
    {
        JpProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        JpEditor ed(proc);
        check(std::abs(ed.getWidth() - W / 2) <= 2, "a project loaded: its size (50 %)");
        auto &sh = ed.getShell();
        auto secs = sh.panel.zoomSections();
        check(secs.size() == 16, "sixteen sections can be zoomed");
        swtd::HelpSettings::setZoom(true);   /* (off by default: the ? menu turns it on) */
        sh.refreshZoom();
        sh.zoom.zoomTo(0);
        check(sh.zoom.zoomedSection() == 0, "a section zoomed");
        sh.zoom.zoomTo(0);
        check(sh.zoom.zoomedSection() == -1, "its name again: back");
        int h0 = sh.layoutH();
        sh.setStudio(true);
        check(sh.layoutH() == h0 && sh.studio.isVisible() && !sh.panel.isVisible(), "STUDIO: the studio view in the panel's place, the same size");
        proc.setValue(P_F_CUT, 0.3f);
        check(std::abs(proc.value(P_F_CUT) - 0.3f) < 0.01f, "the studio view and the panel: one value");
        {   /* a drag on the curves and the faders of light, as the mouse does it; inside every control's edge it is that control */
            auto drag = [&](juce::Point<float> a, juce::Point<float> b) {
                auto *c = sh.studio.getComponentAt(a.toInt());
                if (c == nullptr || c == &sh.studio) return false;
                auto src = juce::Desktop::getInstance().getMainMouseSource(); auto t = juce::Time::getCurrentTime();
                auto la = c->getLocalPoint(&sh.studio, a), lb = c->getLocalPoint(&sh.studio, b);
                auto ev = [&](juce::Point<float> p, bool moved) { return juce::MouseEvent(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, la, t, 1, moved); };
                c->mouseMove(ev(la, false)); c->mouseDown(ev(la, false)); c->mouseDrag(ev(lb, true)); c->mouseUp(ev(lb, true));
                return true;
            };
            proc.setValue(P_F_CUT, 0.5f); proc.setValue(P_F_RES, 0.2f);
            check(drag({ 300, 900 }, { 400, 860 }) && proc.value(P_F_CUT) > 0.55f && proc.value(P_F_RES) > 0.25f, "studio: the filter's curve dragged (cutoff up, resonance up)");
            proc.setValue(P_A_A, 0.0f); proc.setValue(P_A_S, 0.5f);
            check(drag({ 1896, 644 }, { 1996, 644 }) && proc.value(P_A_A) > 0.3f, "studio: the amp envelope's attack dragged");
            const float w0 = proc.value(P_O1_C1);
            check(drag({ 180, 400 }, { 120, 400 }) && proc.value(P_O1_C1) < w0, "studio: OSC 1's wave dragged (control 1)");
            std::vector<bool> has((size_t)JP_NPARAM, false); bool edges = true;
            for (auto *c : sh.studio.controls) {
                has[(size_t)c->index()] = true;
                auto r = c->getBounds();
                auto *hit = sh.studio.getComponentAt(r.getCentreX(), r.getY() + juce::jmin(r.getHeight() / 2, 58));
                if (hit != c) { std::printf("       another control over '%s'\n", c->label.toRawUTF8()); edges = false; }
            }
            check(edges, "studio: no control under another");
            bool all = true;
            for (int i = 0; i < JP_NPARAM; i++) if (!has[(size_t)i]) { std::printf("       not there: %s\n", jp_param_info(i)->id); all = false; }
            check(all, "studio: every parameter has its control");
        }
        sh.setStudio(false);
        check(sh.layoutH() == h0 && sh.panel.isVisible() && !sh.studio.isVisible(), "PANEL: the panel again");
    }
    {
        JpProcessor proc;
        JpEditor ed(proc);
        auto &sh = ed.getShell();
        sh.lfo2Dst = 1;
        check(sh.lfo2Target() == P_L2_FILTER, "LFO 2: the filter key, DEPTH is the filter's");
        sh.touched(P_F_RES);
        float r0 = proc.value(P_F_RES);
        sh.valueStep(3, false);
        check(std::abs(proc.value(P_F_RES) - (r0 + 3.0f / 127.0f)) < 0.002f, "VALUE: three steps of the parameter touched last");
        sh.touched(P_MFX_TYPE);
        float t0 = proc.value(P_MFX_TYPE);
        sh.valueStep(1, false);
        check((int)proc.value(P_MFX_TYPE) == (int)t0 + 1, "VALUE on a choice: the next one");
        float lv = proc.value(P_O1_C1);
        proc.setValue(P_O1_C1, 0.1f);
        check(proc.edited(), "an edit: the patch is marked");
        proc.toggleCompare();
        check(std::abs(proc.value(P_O1_C1) - lv) < 0.01f, "COMPARE: the patch as stored");
        proc.toggleCompare();
        check(std::abs(proc.value(P_O1_C1) - 0.1f) < 0.01f, "COMPARE again: the edit back");
        proc.setValue(P_VOICES, 5);
        int before = proc.getCurrentProgram();
        sh.stepPatch(1);
        check(proc.getCurrentProgram() == before + 1, "the next patch");
        check((int)proc.value(P_VOICES) == 5, "a new patch keeps the polyphony");
        check(sh.context(P_O1_C1) == "detune" || proc.value(P_O1_WAVE) != 0, "the LCD says what CTRL 1 does with the wave");

        /* the overlap check: nothing printed or placed in another's way, everything inside the panel */
        auto bx = sh.panel.boxes();
        int clashes = 0;
        for (size_t i = 0; i < bx.size(); i++) {
            auto &a = bx[i];
            if (a.kind == 2) continue;
            if (!juce::Rectangle<float>(0, 0, (float)W, (float)H).contains(a.r)) { std::printf("    out of the panel: %s\n", a.what.toRawUTF8()); clashes++; }
            for (size_t j = i + 1; j < bx.size(); j++) {
                auto &b = bx[j];
                if (b.kind == 2) {
                    /* a frame's line through a part or a print */
                    auto f = b.r;
                    for (auto edge : { f.withHeight(2.2f), f.withY(f.getBottom() - 2.2f).withHeight(2.2f), f.withWidth(2.2f), f.withX(f.getRight() - 2.2f).withWidth(2.2f) })
                        if (a.r.intersects(edge)) { std::printf("    %s crosses a frame (%.0f %.0f %.0f %.0f)\n", a.what.toRawUTF8(), f.getX(), f.getY(), f.getWidth(), f.getHeight()); clashes++; break; }
                    continue;
                }
                /* (a knob is round: a print in the corner of its square is beside it, not on it) */
                auto roundHit = [](const jp_ui::PanelView::Box &k, const jp_ui::PanelView::Box &o) {
                    auto c = k.r.getCentre(); float rad = k.r.getWidth() * 0.5f;
                    float nx = juce::jlimit(o.r.getX(), o.r.getRight(), c.x), ny = juce::jlimit(o.r.getY(), o.r.getBottom(), c.y);
                    return (nx - c.x) * (nx - c.x) + (ny - c.y) * (ny - c.y) < rad * rad;
                };
                bool ak = a.what.startsWith("knob "), bk = b.what.startsWith("knob ");
                if ((ak && !bk) || (bk && !ak)) { if (!(ak ? roundHit(a, b) : roundHit(b, a))) continue; }
                if (a.r.intersects(b.r)) {
                    auto in = a.r.getIntersection(b.r);
                    if (in.getWidth() < 0.5f || in.getHeight() < 0.5f) continue;
                    std::printf("    %s  x  %s  (%.0f x %.0f)\n", a.what.toRawUTF8(), b.what.toRawUTF8(), in.getWidth(), in.getHeight());
                    clashes++;
                }
            }
        }
        check(clashes == 0, "the panel: no print or part in another's way");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
