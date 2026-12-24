/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (YR-1998) */
#include "Parts.h"
#include "BinaryData.h"
#include <cmath>
#include <algorithm>
#include <map>
#include <vector>
#include "../common/SwtdPicture.h"

using juce::Colour;
using juce::Image;

namespace jp_parts {
namespace {
constexpr float PI = 3.14159265f;
std::map<juce::String, std::vector<Image>> &cache() { static std::map<juce::String, std::vector<Image>> c; return c; }

Image half(const Image &src)
{
    const int w = src.getWidth() / 2, h = src.getHeight() / 2;
    Image o(Image::ARGB, w, h, true, juce::SoftwareImageType());
    const Image::BitmapData a(src, Image::BitmapData::readOnly);
    Image::BitmapData d(o, Image::BitmapData::writeOnly);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            auto *t = (const juce::PixelARGB *)a.getPixelPointer(x * 2, y * 2), *u = (const juce::PixelARGB *)a.getPixelPointer(x * 2, y * 2 + 1);
            auto m = [&](auto f) { return (juce::uint8)((f(t[0]) + f(t[1]) + f(u[0]) + f(u[1]) + 2) / 4); };   /* (premultiplied: right as it is) */
            *(juce::PixelARGB *)d.getPixelPointer(x, y) =
                juce::PixelARGB(m([](const juce::PixelARGB &q) { return (int)q.getAlpha(); }), m([](const juce::PixelARGB &q) { return (int)q.getRed(); }),
                                m([](const juce::PixelARGB &q) { return (int)q.getGreen(); }), m([](const juce::PixelARGB &q) { return (int)q.getBlue(); }));
        }
    return o;
}
const Image &part(const juce::String &name, float pixels)
{
    auto &v = cache()[name];
    if (v.empty()) {
        int n = 0;
        const char *d = BinaryData::getNamedResource((name + "_png").toRawUTF8(), n);
        Image im = d != nullptr ? swtd::soft(juce::ImageFileFormat::loadFrom(d, (size_t)n)) : Image();
        jassert(im.isValid());
        if (!im.isValid()) im = swtd::picture(Image::ARGB, 2, 2, true);
        v.push_back(juce::SoftwareImageType().convert(im.convertedToFormat(Image::ARGB)));
        while (v.back().getWidth() > 24 && v.back().getHeight() > 24) v.push_back(half(v.back()));
    }
    size_t k = 0;
    while (k + 1 < v.size() && (float)v[k + 1].getWidth() >= pixels * 0.92f) k++;
    return v[k];
}
struct Rnd {
    juce::uint32 s;
    explicit Rnd(juce::uint32 x) : s(x * 2654435761u + 12345u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s & 0xffffffu) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};
} // namespace

void releaseCaches() { cache().clear(); }

void draw(juce::Graphics &g, const juce::String &name, juce::Rectangle<float> r, float alpha)
{
    const auto &im = part(name, r.getWidth() * g.getInternalContext().getPhysicalPixelScaleFactor());
    juce::Graphics::ScopedSaveState ss(g);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.setOpacity(alpha);
    g.drawImage(im, r, juce::RectanglePlacement::stretchToFit);
}

void knob(juce::Graphics &g, juce::Point<float> c, float d, juce::uint32 seed, float a)
{
    /* (thirty flutes: four pictures, three degrees apart, turn them; the light stays where it is) */
    const float step = 2.0f * PI / 30.0f;
    float ph = std::fmod(a, step); if (ph < 0) ph += step;
    const int k = (int)std::lround(ph / step * 4.0f) % 4;
    draw(g, "knob" + juce::String((int)((seed / 7u + seed) % 4u)) + "_" + juce::String(k), juce::Rectangle<float>(d * KNOB_PIC, d * KNOB_PIC).withCentre(c));
    /* the pointer: a groove milled into the cap and filled black, its far edge catching the light; paint on the rubber */
    const float R = d * 0.5f, sx = std::sin(a), sy = -std::cos(a);
    auto at = [&](float t, float ox = 0, float oy = 0) { return juce::Point<float>(c.x + sx * R * t + ox, c.y + sy * R * t + oy); };
    g.setColour(Colour(0x66ffffff)); g.drawLine({ at(0.16f, 0.7f, 0.8f), at(0.635f, 0.7f, 0.8f) }, 2.8f);
    g.setColour(Colour(0xff101114)); g.drawLine({ at(0.16f), at(0.64f) }, 2.8f);
    g.setColour(Colour(0x90000000)); g.drawLine({ at(0.755f, 0.6f, 0.9f), at(0.955f, 0.6f, 0.9f) }, 3.4f);
    g.setColour(Colour(0xffe9e7df).withAlpha(seed % 5u == 0 ? 0.70f : 0.90f)); g.drawLine({ at(0.755f), at(0.955f) }, 2.9f);
    if (seed % 3u == 0) { g.setColour(Colour(0x70101010)); auto q = at(0.80f + 0.1f * (float)(seed % 11u) / 11.0f); g.fillEllipse(q.x - 1.0f, q.y - 0.7f, 2.0f, 1.4f); }
}
void dial(juce::Graphics &g, juce::Point<float> c, float d, int click)
{
    draw(g, "dial" + juce::String(((click % 12) + 12) % 12), juce::Rectangle<float>(d * 158.0f / 88.0f, d * 158.0f / 88.0f).withCentre(c));
}
void cap(juce::Graphics &g, juce::Point<float> c, juce::uint32 seed, float s)
{
    draw(g, "cap" + juce::String((int)((seed / 11u) % 6u)), juce::Rectangle<float>(CAP_W * s, CAP_H * s).withCentre(c));
}
void slot(juce::Graphics &g, juce::Rectangle<float> r)
{
    /* (the picture: 34 x 296 units, its slot 11 x 272; the ends as they are, the middle as long as it has to be) */
    const float k = g.getInternalContext().getPhysicalPixelScaleFactor(), sx = r.getWidth() / 11.0f;
    const auto &im = part("slot", 34.0f * sx * k);
    const int iw = im.getWidth(), ih = im.getHeight(), e = (int)std::lround((float)ih * 40.0f / 296.0f);
    const float w = 34.0f * sx, x = r.getCentreX() - w * 0.5f, y0 = r.getY() - 12.0f * sx, y1 = r.getBottom() + 12.0f * sx, he = 40.0f * sx;
    juce::Graphics::ScopedSaveState ss(g);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.setOpacity(1.0f);
    auto piece = [&](float ty, float th, int iy, int hh) {
        auto sub = im.getClippedImage({ 0, iy, iw, hh });
        g.drawImage(sub, juce::Rectangle<float>(x, ty, w, th), juce::RectanglePlacement::stretchToFit);
    };
    piece(y0, he, 0, e);
    piece(y0 + he, (y1 - he) - (y0 + he), e, ih - 2 * e);
    piece(y1 - he, he, ih - e, e);
}
void key(juce::Graphics &g, juce::Point<float> c, juce::uint32 seed, bool down)
{
    draw(g, down ? juce::String("keydn") : "key" + juce::String((int)((seed / 5u) % 3u)), juce::Rectangle<float>(96.0f, 72.0f).withCentre(c));
}
void led(juce::Graphics &g, juce::Point<float> c, float r, float on, float room)
{
    on = juce::jlimit(0.0f, 1.0f, on);
    if (on > 0.02f) {
        /* the light it throws on the panel: strong at the lens, a long faint tail, nothing at the edge */
        const float gr = juce::jmin(r * 4.6f, room);
        juce::ColourGradient glow(Colour(0xffff3a1e).withAlpha(0.62f * on), c.x, c.y, Colour(0x00ff2410), c.x + gr, c.y, true);
        glow.addColour(0.28, Colour(0xffff2c14).withAlpha(0.42f * on)); glow.addColour(0.5, Colour(0xffff2410).withAlpha(0.16f * on)); glow.addColour(0.75, Colour(0xffff2410).withAlpha(0.045f * on));
        g.setGradientFill(glow); g.fillEllipse(c.x - gr, c.y - gr, gr * 2, gr * 2);
    }
    const auto box = juce::Rectangle<float>(24.0f, 24.0f).withCentre(c).withSizeKeepingCentre(24.0f * r / 5.4f, 24.0f * r / 5.4f);
    draw(g, "led0", box);
    if (on > 0.02f) draw(g, "led1", box, on);
}
void rackSlot(juce::Graphics &g, juce::Point<float> c) { draw(g, "ear", juce::Rectangle<float>(80.0f, 56.0f).withCentre(c)); }
void rackScrew(juce::Graphics &g, juce::Point<float> c, int which) { draw(g, "screw" + juce::String(which & 1), juce::Rectangle<float>(62.0f, 62.0f).withCentre(c)); }
void bezel(juce::Graphics &g, juce::Rectangle<float> gl)
{
    draw(g, "bezel", { gl.getX() - 30.0f * gl.getWidth() / 360.0f, gl.getY() - 30.0f * gl.getHeight() / 130.0f, gl.getWidth() * 420.0f / 360.0f, gl.getHeight() * 190.0f / 130.0f });
}
void glass(juce::Graphics &g, juce::Rectangle<float> r)
{
    /* the bezel's shadow on the glass (the light comes from the upper left), what the room mirrors in it, a little dust in a corner */
    juce::ColourGradient t(Colour(0x9c000000), 0, r.getY(), Colour(0x00000000), 0, r.getY() + 12.0f, false); g.setGradientFill(t); g.fillRect(r.withHeight(12.0f));
    juce::ColourGradient l(Colour(0x80000000), r.getX(), 0, Colour(0x00000000), r.getX() + 9.0f, 0, false); g.setGradientFill(l); g.fillRect(r.withWidth(9.0f));
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(r.getSmallestIntegerContainer());
        draw(g, "glass", r);
        Rnd rn(0x61A5u);
        for (int k = 0; k < 16; k++) {
            const float x = r.getRight() - rn.next() * rn.next() * r.getWidth() * 0.6f, y = r.getBottom() - rn.next() * rn.next() * r.getHeight() * 0.5f, s = 0.6f + rn.next() * 0.9f;
            g.setColour(Colour(0xffe8ecee).withAlpha(0.10f + 0.16f * rn.next())); g.fillEllipse(x, y, s, s * 0.8f);
        }
        juce::Path h; const float hx = r.getX() + r.getWidth() * 0.80f, hy = r.getY() + r.getHeight() * 0.80f;
        h.startNewSubPath(hx, hy); h.cubicTo(hx + 7, hy - 8, hx + 13, hy + 3, hx + 21, hy - 4);
        g.setColour(Colour(0x30f0f0ec)); g.strokePath(h, juce::PathStrokeType(0.7f));
    }
}

void dust(juce::Graphics &g, juce::Rectangle<float> area, const std::vector<juce::Rectangle<float>> &corners, juce::uint32 seed,
          const std::vector<juce::Rectangle<float>> &print)
{
    Rnd r(seed);
    auto speck = [&](float x, float y, float s, float a) {
        /* (a crumb, not a dot: two or three bits together, its own small shadow at the lower right) */
        g.setColour(Colour(0xff000000).withAlpha(a * 0.55f)); g.fillEllipse(x + s * 0.35f, y + s * 0.4f, s, s * 0.8f);
        const Colour c = Colour(0xffd9d3c6).interpolatedWith(Colour(0xffbfc4ca), r.next()).withAlpha(a);
        g.setColour(c); g.fillEllipse(x, y, s, s * (0.55f + 0.4f * r.next()));
        if (s > 1.3f) g.fillEllipse(x + s * 0.5f * r.bi(), y + s * 0.4f * r.bi(), s * 0.6f, s * 0.5f);
    };
    const int n = (int)(area.getWidth() * area.getHeight() / 24000.0f);
    for (int k = 0; k < n; k++) speck(area.getX() + r.next() * area.getWidth(), area.getY() + r.next() * area.getHeight(), 0.7f + 1.5f * r.next() * r.next(), 0.16f + 0.30f * r.next());
    /* where nobody wipes: along the lower and left edges of the parts' feet */
    for (auto &c : corners) {
        if (r.next() < 0.45f) continue;
        const int m = 2 + (int)(r.next() * 6.0f);
        for (int k = 0; k < m; k++) {
            const float t = r.next();
            speck(c.getX() + t * c.getWidth(), c.getBottom() - 1.0f + 5.0f * r.next() * r.next(), 0.6f + 1.2f * r.next(), 0.18f + 0.30f * r.next());
        }
    }
    /* hairs: a few, thin, curled, each lying on its shadow */
    const int hairs = juce::jmax(3, (int)(area.getWidth() * area.getHeight() / 230000.0f));
    for (int k = 0; k < hairs; k++) {
        const float x = area.getX() + (0.03f + 0.94f * r.next()) * area.getWidth(), y = area.getY() + (0.03f + 0.94f * r.next()) * area.getHeight();
        const float a = r.next() * 2.0f * PI, len = 14.0f + 24.0f * r.next(), b = r.bi() * 0.9f;
        juce::Path p; p.startNewSubPath(x, y);
        p.cubicTo(x + std::cos(a + b) * len * 0.4f, y + std::sin(a + b) * len * 0.4f, x + std::cos(a - b) * len * 0.7f, y + std::sin(a - b) * len * 0.7f,
                  x + std::cos(a + b * 0.5f) * len, y + std::sin(a + b * 0.5f) * len);
        const auto pb = p.getBounds().expanded(6.0f);
        if (std::any_of(print.begin(), print.end(), [&](auto &q) { return q.intersects(pb); })) continue;
        auto sh = p; sh.applyTransform(juce::AffineTransform::translation(0.8f, 1.1f));
        g.setColour(Colour(0x48000000)); g.strokePath(sh, juce::PathStrokeType(0.9f));
        g.setColour((r.next() < 0.6f ? Colour(0xffd6d2ca) : Colour(0xff8d8a86)).withAlpha(0.30f + 0.22f * r.next()));
        g.strokePath(p, juce::PathStrokeType(0.55f + 0.25f * r.next(), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}
} // namespace jp_parts
