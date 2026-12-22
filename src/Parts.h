/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (YR-1998) */
/* The panel's parts: photographs of a kind - modelled in 3D and rendered under one window light (tools/parts/render_parts.py,
 * res/parts), each with its own shadow in the picture's alpha. No two alike: the variant and the wear follow the place. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace jp_parts {
/* a part's picture into r (from the half nearest above the wanted size: scaled down in one step its grain would flicker) */
void draw(juce::Graphics &g, const juce::String &name, juce::Rectangle<float> r, float alpha = 1.0f);
void releaseCaches();

constexpr float KNOB_PIC = 1.8f;                 /* a knob's picture: so many diameters wide */
void knob(juce::Graphics &g, juce::Point<float> c, float d, juce::uint32 seed, float angle);   /* angle: radians from the top */
void dial(juce::Graphics &g, juce::Point<float> c, float d, int click);                        /* an encoder, twelve clicks a turn */
constexpr float CAP_W = 108.0f, CAP_H = 92.0f;   /* a fader cap's picture (the cap: 54 x 34 in its middle) */
void cap(juce::Graphics &g, juce::Point<float> c, juce::uint32 seed, float scale);
void slot(juce::Graphics &g, juce::Rectangle<float> r);                                        /* r: the slot itself, any length */
void key(juce::Graphics &g, juce::Point<float> c, juce::uint32 seed, bool down);
void led(juce::Graphics &g, juce::Point<float> c, float r, float on, float room);              /* room: where the glow has to end */
void rackSlot(juce::Graphics &g, juce::Point<float> c);
void rackScrew(juce::Graphics &g, juce::Point<float> c, int which);
void bezel(juce::Graphics &g, juce::Rectangle<float> glass);
void glass(juce::Graphics &g, juce::Rectangle<float> r);
/* what settles on a panel in a studio: a few specks and hairs, more of them where nobody wipes (at the feet of the parts) */
void dust(juce::Graphics &g, juce::Rectangle<float> area, const std::vector<juce::Rectangle<float>> &corners, juce::uint32 seed,
          const std::vector<juce::Rectangle<float>> &print = {});     /* print: no hair lies across a name */
}
