# YR-1998

**Bis Version 0.1 hieß YR-1998 „JP8888“, bis 0.3 „ACHTACHT“.** Beim Update die alte `JP8888.vst3` bzw. `ACHTACHT.vst3` (Mac: auch `.component` und `.app`) löschen, sonst steht das Plugin zweimal in der Liste. Eigene Patches und Einstellungen werden beim ersten Start nach `Dokumente/YR-1998` übernommen; alte Projekte laden wie gewohnt.

A polyphonic synthesizer by **swtdr34mz**, in the spirit of the Roland JP-8080 – the
SUPER SAW, the FEEDBACK OSC, TRI MOD, the thirteen multi-effects and the arpeggio with its beat patterns, laid out
as a rack front (envelopes, cutoff and resonance on faders) in deep blue satin and matt black, with brass print and
aluminium-capped knobs - a knob, fader or key for every function.
VST3 for Windows, VST3 / AU / Standalone for the Mac (with an installer), VST3 / LV2 / Standalone for Linux.

![YR-1998](docs/panel.jpg)

## Klang

- **OSC 1:** SUPER SAW (CTRL 1 Detune, CTRL 2 Mix der sechs Nachbarn), TRI MOD (Spread, Modulation), NOISE (Farbe,
  Resonanz auf dem gespielten Ton), FEEDBACK OSC (Feedback, Länge), SQUARE (Pulsbreite, PWM von LFO 1), SAW (Sync im
  Inneren, Sync von LFO 1), TRIANGLE (Wavefolder, Fold von LFO 1).
- **OSC 2:** Square, Saw, Triangle, Noise mit CTRL 1 / 2, RANGE (±24 Halbtöne), FINE, SYNC auf OSC 1.
- **OSC COMMON:** BALANCE, X-MOD (OSC 2 moduliert die Frequenz von OSC 1), RING, LFO 1 auf die Tonhöhe, OSC SHIFT
  (±2 Oktaven), Pitch-Hüllkurve (Attack, Decay, Depth).
- **Filter:** HPF / BPF / LPF, -12 oder -24 dB, Cutoff, Resonanz, Key Follow, LFO 1, eigene Hüllkurve mit Velocity.
- **Amp:** Level, LFO 1 (Tremolo), Velocity, eigene Hüllkurve.
- **LFO 1:** Tri, Saw, Square, S&H, Rate, Fade, Tempo-Sync (Taste *tempo*). **LFO 2:** Rate, Depth auf Pitch /
  Filter / Amp (Ziel mit den drei Tasten wählen; benutzte Ziele leuchten schwach).
- **Voice:** Mono, Legato, Unison (mit Detune), Portamento, Bend Range, 4–16 Stimmen (10 wie beim JP-8080).
- **Arpeggio:** Up, Down, Up&Down, Random, As Played über 1–4 Oktaven, 16 Beat-Patterns (1/4 … 1/32, Swing, Trance
  Gate, Gallop, Echo, Seq A/B …), eigenes Tempo oder das der DAW, Hold.
- **Effekte:** Tone (Bass, Treble), Multi-FX (Super Chorus Slow/Mid/Fast/Clear, Flanger Slow/Deep/Fast, Deep Phasing,
  Jet Phasing, Twisting, Freeze Phase 1/2, Distortion), Delay (Panning L>R, R>L, Short, Long; Mono Short, Long; frei
  oder im Tempo).
- **46 Werks-Patches:** Leads, Pads, Bässe, Poly, Arpeggios, Effekte.

## Bedienung

- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Rechtsklick:** das Menü der DAW (MIDI Learn,
  Automation) – auf Reglern und Tasten. **CC 74** verschiebt den Cutoff um die Reglerstellung herum, ohne ihn
  festzuhalten. Mod-Rad (Vibrato), Pitchbend, Aftertouch (auf den Cutoff), Sustain.
- **Display:** zeigt den zuletzt bewegten Parameter mit Wert – bei CTRL 1 / 2 auch, was der Regler bei dieser Wellenform
  tut. Klick aufs Display: Patch-Liste; Mausrad: nächster Patch.
- **VALUE:** stellt den zuletzt bewegten Parameter in Schritten (z. B. die Tempo-Teilung von LFO / Delay), sonst den
  Patch. **dec / inc:** Patch zurück / vor, **write:** speichern (Dokumente/YR-1998/Patches), **compare:**
  gespeicherte Fassung gegen die bearbeitete.
- **Section-Zoom:** Auf den Namen einer Sektion klicken (eine Lupe erscheint) – sie kommt groß und scharf nach vorn.
  Zurück: das X, ESC, ein Klick daneben oder nochmal auf den Namen.

![Section-Zoom](docs/zoom.jpg)

- **STUDIO** (im PATCH-Feld) schaltet auf die STUDIO VIEW um: alle Parameter auf einem Schirm, Wellenformen, Filter und
  Hüllkurven als Kurven zum Ziehen, dazu Signal und Stimmen live. **PANEL** schaltet zurück.

![YR-1998 STUDIO VIEW](docs/studio.jpg)

- Die Fenstergröße (an der Ecke ziehen) merkt sich das Plugin – im Projekt und für die nächste Instanz.

## Download

[Releases](https://github.com/swtdr34mz-afk/JP8888/releases) → the newest → **YR-1998-<Version>-Windows.zip**,
**YR-1998-<Version>-macOS.pkg** (installer) / **…-macOS.zip** or **…-Linux.tar.gz**.

## Installieren

- **Windows:** Zip entpacken, den Ordner `YR-1998.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren, in der
  DAW die Plugins neu einlesen. Hersteller: swtdr34mz.
- **Mac:** `YR-1998-<Version>-macOS.pkg` doppelklicken – VST3, AU und App landen in den richtigen Ordnern, kein Terminal nötig.
  Beim ersten Mal: Systemeinstellungen → Datenschutz & Sicherheit → *Trotzdem öffnen*.
- **Linux:** `tar xzf YR-1998-<Version>-Linux.tar.gz`; `YR-1998.vst3` nach `~/.vst3/`, `YR-1998.lv2` nach `~/.lv2/`. `YR-1998` ist
  die Standalone-App.

## MPC

YR-1998 also runs on the MPC (MPC OS 3.10.1 or newer, Enhancements and External Plugin Support on): the release has
`YR-1998-<version>-mpc-armv7.zip` / `-mpc-aarch64.zip` (Open MPC Plugin Manager) and `-mpc-sdk.zip` (the plugin folder
for "VST2 Plugins"). Details: [mpc/plugin/README.md](mpc/plugin/README.md).

## Building

    cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release

JUCE 8 comes from GitHub (or `-DJP_JUCE_DIR=/path/to/JUCE`). The engine (`dsp/`) is plain C; its tests:

    cd tests && mkdir -p out && cc -O2 -o demo demo.c ../dsp/[a-z]*.c -lm && ./demo

The factory (Init Patch, three SIGNATURE sounds) stands at the end of `dsp/presets.c`; the old bank above it was made by
`tools/make_presets.py` and goes through `jp_upgrade_values`. `tools/render` draws the panel without a DAW and checks it
(`jp_ui_test`: nothing on the panel in another's way).

The knobs' curves (`dsp/jp_law.h`) follow measurements others have published: the JT-8000 / JT-80x0 project by Kris Bishop
([M-vance](https://github.com/bk40-home/M-vance)) and Adam Szabo's "How to Emulate the Super Saw". Only their measured figures are used; the code is our own.

JP-8080 is a trademark of Roland Corporation; YR-1998 is an independent instrument, unofficial and not affiliated with Roland.
