# HANDOFF

## Facelift (22.12.2026, PR 58)
- Bauteile sind 3D-Renderbilder: `tools/parts/render_parts.py` (Blender, `pip install bpy`, ca. 15 min) -> `res/parts/*.png`, gezeichnet in
  `src/Parts.cpp`. Regler: 4 Varianten x 4 Rillenstellungen, Zeiger im Code. Staub und Haare: `jp_parts::dust`.
- Panel 2720 x 1560, Raster in `PanelView::build` (Fader ueberall 100 auseinander, Reglerreihen auf gemeinsamen Hoehen).
- STUDIO VIEW (`src/StudioView.cpp`, nach dem Vorbild von DR34MLESS) ersetzt die Fader-Seite; Zustand weiter in `uiPalette` (1 = STUDIO).
- Offen: MPC-Seiten haben die neue Farbe, aber noch die alten gezeichneten Bauteile; Homepage-/Manual-Bilder nach dem Release tauschen.

## Klang-Umbau (22.12.2026)
- Regler-Gesetze in `dsp/jp_law.h` (Messwerte der Original-Firmware aus JT-80x0/M-vance und Szabo; nur Fakten, kein GPL-Code
  und keine Tabellen übernehmen). Stimmen laufen 2-fach (`JP_OS`), Halbband-Filter in `jp.c`; MULTI-FX = ein Paar-Prinzip in `fx.c`.
- Alte Projekte/Patches: `jp_upgrade_values` (`dsp/params.c`), erkannt am Attribut `laws` (Projekt) bzw. `version` (Patch) < `JP_LAWS`.
  Ändert sich noch einmal ein Regler-Gesetz: `JP_LAWS` erhöhen und die Umrechnung ergänzen.
- `tools/make_presets.py` nicht mehr über `presets.c` schreiben lassen (Fabrik steht am Dateiende von Hand).
- Bewusst anders als das Original: LFO 2 wirkt immer (dort nur mit Modwheel), Delay-Zeitregler exponentiell, Verzerrer eigen.
- Offen: Abgleich mit Aufnahmen eines echten JP-8080 (gibt es noch nicht; C0PYC4T-User fragen). MPC-CPU mit dem 2-fachen Takt auf
  echter Hardware ungetestet; arm32 läuft deshalb mit `JP_OS 1` (steht in `jp.c`).

## Stand (9.12.2026)
- MPC-Version in `mpc/` (wie DR34MLESS/HARTERMIST): `mpc/plugin/src/Yr1998Mpc.cpp` (Engine aus `dsp/` als C++),
  `mpc/build.py`, Host-Test `mpc/test/`, Skin-Renderer `mpc/skin/` (VST-Art aus `src/Art.cpp`), Skins in
  `mpc/plugin/skins/`, Katalog-Eintrag `mpc/catalog/`. CI-Job `mpc` baut arm32/arm64 und hängt die Zips an den Release.
- Seiten füllen den Bildschirm (große Regler/Tasten für die MPC Live 3).

## Offen / nächster Schritt
- Nach dem Release: Homepage-MPC-Karte und Open-MPC-Katalog-PR (Fork-Branch `add-yr-1998`, Datei aus `mpc/catalog/`).
- CPU auf echter MPC-Hardware ungetestet (Stimmen-Standard 6 auf arm32, 8 auf arm64).

## Skins neu erzeugen
    cmake -S mpc/skin -B build-skin -DYR_JUCE_DIR=/path/to/JUCE && cmake --build build-skin -j2
    build-skin/yr1998_skin_render_artefacts/Release/yr1998_skin_render mpc/build/skin-render
    python3 mpc/skin/make_skin.py mpc/build/skin-render mpc/plugin/skins
