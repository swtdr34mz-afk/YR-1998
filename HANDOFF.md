# HANDOFF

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
