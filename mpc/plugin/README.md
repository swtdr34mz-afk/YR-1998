# YR-1998 for the MPC

A virtual-analog polysynth by **swtdr34mz**, the same engine as the YR-1998 VST3.

## Installieren

1. Den Ordner `swtdr34mz - VST - YR-1998` in den Ordner `VST2 Plugins` auf einem Laufwerk der MPC kopieren
   (USB-Stick, SD-Karte oder interne SSD) - oder über den OpenMPC Plugin Manager.
2. Auf der MPC: *Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support* einschalten
   (MPC OS 3.10.1 oder neuer), neu starten.
3. Eine Plugin-Spur anlegen, als Plugin **YR-1998** (Hersteller swtdr34mz) wählen.

## Seiten (Funktionstasten)

Große Regler und Tasten über den ganzen Bildschirm, für den Finger auf dem kleinen Display gemacht. Ein zweiter Druck
auf dieselbe Funktionstaste öffnet deren zweite Seite.

| Taste | Seite | 2× gedrückt |
|---|---|---|
| 1 | **OSC**: OSC 1 (Wave, Control 1/2), OSC 2 (Wave, Range, Fine, Control 1/2, Sync, Ring), Mix (Balance, X-Mod, Shift) | **PITCH**: Pitch-Modulation (LFO 1, Hüllkurve), Portamento, Bend Range, Wheel Vibrato |
| 2 | **FILTER**: Typ, Flanke, Cutoff, Resonance, Env Depth, Key Follow, LFO 1, Velocity; Filter-Hüllkurve als Fader | **AMP**: Amp-Hüllkurve als Fader, Level, LFO 1, Velocity, Aftertouch, Bass, Treble |
| 3 | **LFO**: LFO 1 (Rate, Fade, Wave, Sync), LFO 2 (Rate, Pitch, Filter, Amp) | – |
| 4 | **FX**: Multi-FX (Typ, Level), Delay (Typ, Sync, Time, Feedback, Level) | – |
| 5 | **ARP**: Arp an/aus, Hold, Host Sync, Pattern, Tempo, Mode, Range | **MENU**: Mono, Legato, Unison, Detune, VCM, Master Tune, Stimmen, Volume, INIT |

Regler: ziehen oder mit dem Q-Link drehen; Doppeltipp öffnet das große Werte-Fenster (bei Auswahlen die Liste).
Tasten: antippen. Die Q-Links drehen auf jeder Seite bis zu vier Gruppen. Im Track-Modus liegen die wichtigsten Regler
(Filter, Oszillatoren, Hüllkurven, LFO, Delay, Volume) auf den 16 Q-Links. Arpeggio, LFO- und Delay-Sync laufen im
Tempo der MPC. Stimmen: 6 auf den 32-Bit-MPCs, sonst 8 (bis 16 im MENU, wenn die CPU es schafft).

Unofficial and independent: YR-1998 is its own instrument, not made, endorsed or supported by any synthesizer maker.
