/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The panel as a picture (for the README, the website, checking the look without a DAW):
 *   jp_render out.png [patch] [scale] [page: panel, studio] [zoom: a section's name]                                   */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 1;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    juce::String lay = argc > 4 ? juce::String(argv[4]) : juce::String("panel");
    bool faders = lay == "studio";
    juce::String zoom = argc > 5 ? juce::String(argv[5]) : juce::String();
    {
        JpProcessor proc;
        proc.setCurrentProgram(preset);
        proc.uiPalette.store(faders ? 1 : 0);
        {   /* (a chord held: the studio view's signal and voices) */
            proc.setPlayConfigDetails(0, 2, 48000.0, 512); proc.prepareToPlay(48000.0, 512);
            juce::AudioBuffer<float> buf(2, 512);
            for (int k = 0; k < 120; k++) {
                juce::MidiBuffer m;
                if (k == 0) for (int n : { 45, 57, 60, 64 }) m.addEvent(juce::MidiMessage::noteOn(1, n, 0.8f), 0);
                proc.processBlock(buf, m);
            }
        }
        JpEditor ed(proc);
        auto &shell = ed.getShell();
        shell.setTransform({});
        shell.panel.renderFaceNow(juce::jlimit(1.0f, 2.5f, std::ceil(scale * 2.0f) / 2.0f));
        if (zoom.isNotEmpty()) {
            auto secs = shell.panel.zoomSections();
            auto area = shell.panel.sectionArea(zoom);
            for (int i = 0; i < (int)secs.size(); i++)
                if (secs[(size_t)i].area == area) shell.zoom.zoomTo(i);   /* (not on screen: at once) */
        }
        shell.panel.tick();
        shell.studio.tick();
        auto img = shell.createComponentSnapshot(shell.getLocalBounds(), true, scale);
        if (juce::SystemStats::getEnvironmentVariable("EDITOR", {}).isNotEmpty()) {
            for (auto *c : ed.getChildren()) if (dynamic_cast<welcome::Card *>(c) != nullptr) c->setVisible(false);
            ed.resized();   /* the shell's own scale again */
            img = ed.createComponentSnapshot(ed.getLocalBounds(), true, 2.0f);
        }   /* (the ? and Ko-fi too) */
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
