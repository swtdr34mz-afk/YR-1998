/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The panel's materials, drawn once and kept as images at the resolution the screen needs: the lacquer (the body's
 * colour, with flake in it; its fine orange peel lit pixel by pixel by a desk lamp over the top right - its reflection
 * shows only where the coat is smoother, fingerprints show in it as oil does, dust lies on it), the black knobs
 * (each a shade different), the grey rubber keys, the LEDs, the display's glass, the rack ears' slots and screws. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <vector>
#include <atomic>

namespace jp_art {

struct Print { juce::Point<float> at; float size, angle; juce::uint32 seed; };     /* a fingerprint */
struct Light { float lx, ly, lz, vx, vy, vz; };          /* the lamp and the eye, in panel units (z: above it) */
extern const Light LAMP;

/* the lacquer (with its dust, under every control); flake: how much metal is in it */
/* zones: areas printed in another colour (the JP's dark section boxes) - the ink lies in the same coat, so the
   grain, the lamp's reflection, the oil and the dust are there too; under the ink no flake shows */
struct Zone { juce::Rectangle<float> r; float radius; juce::Colour c; float gloss; };
juce::Image paint(int w, int h, float scale, juce::Colour base, juce::uint32 seed, Light light,
                  const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints,
                  const std::atomic<bool> *abort = nullptr, float grain = 1.0f, float flake = 0.0f,
                  juce::Rectangle<float> part = {}, const std::vector<Zone> *zones = nullptr);
/* the room's light over the whole face (the knobs and keys too): brighter under the lamp, falling off toward the
   corners - drawn over everything, at its size */
void roomLight(juce::Graphics &g, juce::Rectangle<float> area, Light light);
void releaseCaches();

void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black = true);
void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth);
void jack(juce::Graphics &g, juce::Point<float> c, float r);
void led(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float on, float room = 1000.0f);
/* a scratch: through the coat to the metal (bright, its edges dark); from a, its way and length; deep 0..1 */
void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed);
/* a chipped corner: the paint gone, the aluminium under it (corner: 0 TL 1 TR 2 BL 3 BR) */
void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed);
/* a scratch in glass: only where it catches the light */
void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed);
juce::Image knob(float diameter, juce::uint32 seed, float scale);
juce::Image jpKnob(float diameter, juce::uint32 seed, float scale);  /* the JP-8080's: fluted black skirt, pale grey cap */       /* a black knob (its line drawn as it turns) */
void powerButton(juce::Graphics &g, juce::Rectangle<float> r);
void jpKey(juce::Graphics &g, juce::Rectangle<float> r, bool down, juce::uint32 seed, juce::Colour top, juce::Colour bottom);
void rubberButton(juce::Graphics &g, juce::Point<float> c, float r, float lit, bool down, juce::uint32 seed);
void vfdGlass(juce::Graphics &g, juce::Rectangle<float> r);
void rackSlot(juce::Graphics &g, juce::Rectangle<float> r);
void rackScrew(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed);

/* the fader palette (as on SCHULTZ and JD-NEIN): a slider cap lit by the lamp (52 x 44 units, its centre at 26, 20;
   cx, cy: where it stands), its slot, a section's printed band */
juce::Image cap(juce::uint32 seed, float scale, float cx, float cy);
constexpr float CAP_W = 52, CAP_H = 44, CAP_CX = 26, CAP_CY = 20;
void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r);
void stripe(juce::Graphics &g, juce::Rectangle<float> r, juce::Colour c, juce::uint32 seed);

} // namespace jp_art
