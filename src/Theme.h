/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (JP8888) */
/* The colours of JP8888 - all of them, in one place: the panel and the fader page read them from here. */
#pragma once
#include <juce_graphics/juce_graphics.h>

/* The palette: the body a deep blue metallic in satin, the sections a matt black print with crisp edges, brass titles,
 * white print, brushed aluminium knob caps, dark rubber keys, a cyan VFD. */
namespace jp_theme {
using juce::Colour;
/* the body: the lacquer the sections sit in */
const Colour BODY(0xff1a3b5e);
/* the sections: a black print in the coat (matt, crisp edges) */
const Colour BOX(0xff151517), BOX_EDGE(0x00000000);
/* the print: the sections' titles, the labels, the group names and their lines, the scales */
const Colour TITLE(0xffe2b04e), PRINT(0xfff3f2ec), SUB(0xffc3d2e2), GROUP(0xfff3f2ec), SCALE(0xffe9e8e2);
/* the brand on the body */
const Colour BRAND(0xffe2b04e), BRAND2(0xfff3f2ec);
/* the keys (rubber) and their LEDs */
const Colour KEY_TOP(0xff35363a), KEY_BOTTOM(0xff111214), LED(0xffff2a14);
/* the display: a green VFD behind smoked glass */
const Colour VFD_BG(0xff050806), VFD_ON(0xff52dcf5), VFD_GLOW(0x4052dcf5), VFD_OFF(0x0c52dcf5);
/* the fader page's small windows */
const Colour WIN_TEXT(0xff52dcf5);
}
