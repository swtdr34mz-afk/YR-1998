# Changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.7
- Fix: the DAW's stop now ends every note, also while the sustain pedal is down, and a very short note right after it no longer rings on

## 2.6
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 2.5
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 2.4
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 2.3
- New colour: the panel and the MPC pages are now in a deep midnight blue instead of green
- More room: the panel is larger, every section on one grid, the faders further apart, EFFECTS over its whole width
- Knobs, fader caps, keys, LEDs, screws and the display are now modelled and rendered in 3D, each with its own wear; the glass mirrors a window, a little dust and a hair here and there
- MPC: all eight pages with the new rendered knobs, faders, keys and LEDs
- STUDIO VIEW replaces the fader page: every parameter on one screen, the waves, the filter and the envelopes as curves you can drag, faders of light, the live signal and the voices (the STUDIO key in the PATCH section)
- The glow of the red LEDs is round everywhere (it was cut off at the lists' edges)

## 2.2
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 2.1
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 2.0
- The whole sound engine rebuilt after published measurements of the original JP-8000/8080 firmware: oscillators, filter, envelopes, LFOs and effects now follow its curves
- SUPER SAW: seven raw saws at twice the sample rate, no more distortion in front of the filter - open, wide and clean, also up high
- Filter: a real resonance (24 dB is now two resonant stages), cutoff from 13 Hz to 21 kHz, the full 10 octaves of envelope depth
- Envelopes with the original's curves and times: snappier in the middle, up to 24 seconds of attack at the top
- LFO rates and all modulation depths like the original: fine around the centre, up to two octaves at the end
- MULTI-FX rebuilt: super chorus, flangers, phasers and freeze phase as the original's stereo pair, tone control with its broad shelves
- TRIANGLE MOD, SAW shape, NOISE, FEEDBACK OSC and CROSS MOD work like the original's
- New Init Patch and three new SIGNATURE sounds
- Old projects and your own patches are converted when they load, as close as it gets; written automation of knobs is not, so check it
- Fix: the delay could read one sample past its memory

## 1.4
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.3
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.2
- New: the preset menu opens your patch folder (Explorer, Finder or file manager) and imports patchs: .jp8888 files or a .zip of them. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.7
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.6.16
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 0.6.15
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.6.14
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.6.13
- Fix: envelope times and levels now take effect at once. Before, after a patch change or an automation jump they slid to the new value over a few dozen milliseconds, so a note played right after could get the old envelope (e.g. a slow pad attack heard as a hard hit).

## 0.6.12
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 0.6.11
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.6.10
- Smoother knobs (two smoothing stages, so DAW automation and the knob's steps glide without stairs): filter sweeps without zipper noise <!-- no-announce -->
- OSC 1 SAW with CONTROL 1 (the sync inside it): its edges band-limited, far less aliasing on high notes <!-- no-announce -->

## 0.6.9
- Sound: a new output stage keeps big chords clean - a limiter rides the level instead of clipping, shrill highs tamed, never past -3 dBFS. <!-- no-announce -->

## 0.6.8
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 0.6.7
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.6.6
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.6.5
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 0.6.4
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.6.3
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 0.6.2
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.6.1
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.6.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - Super Saw Pad (pad), Brass 1998 (poly) and Reese 1998 (bass). YR-1998 is an instrument to learn, not a preset dispenser
- Already had YR-1998? Your own patches stay right where they are, and the old factory patches are kept for you in Presets/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 0.5.2
- Tooltips explain every control: hover a knob, key or fader for a line on what it does (from the new manual on the homepage).

## 0.5.1
- Fix: knobs and caps are fully solid - nothing shows through them anymore.

## 0.5.0
- YR-1998 for the MPC: the same engine as a standalone MPC plugin (arm32 and arm64), with eight large touch pages (OSC, PITCH, FILTER, AMP, LFO, FX, ARP, MENU), the factory sounds as programs and the Q-Links mapped

## 0.4.1
- MPE: switch it on in the patch menu - each note its own pitch bend (48 semitones), pressure and slide (CC 74); saved with the project

## 0.4.0
- New: VCM (the fader view, VOICE, also on the phone): every voice gets its own small, fixed character - its oscillators a few cents off, its filter a little brighter or darker, its envelopes a shade quicker or slower - like a real instrument built from voice cards. 0 = off, so existing sounds stay as they are.
- New: PHONE - play the main controls from your phone on the same Wi-Fi (scan the QR code).
- New: the ? beside PHONE: tooltips and Section zoom on or off (off by default).

## 0.3.11
- New: Cmd/Ctrl-click a knob or fader and type its value (Enter sets it, Esc or a click elsewhere cancels). Hovering a control now shows its name.

## 0.3.10
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.3.9
- Tests: the click test also switches the effect to distortion and moves its level. <!-- no-announce -->

## 0.3.8
- Tests: a click test (wave, the effects in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 0.3.7
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 0.3.6
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 0.3.5
- Fix: your own patches stay selected. After WRITE (or loading one of yours) the panel no longer jumps back to the last factory patch, and a project or DAW preset now remembers which patch was open, yours included (Cubase). (Thanks for the reports on Discord!)

## 0.3.4
- Fix: the delay no longer cuts off when the DAW plays back recorded notes. Hosts like FL Studio send "all notes off" at stop and loop ends; that used to wipe the delay and effects. Now the notes just end like released keys and the echoes ring out.

## 0.3.3
- The display now also shows what you turn on a MIDI controller (MIDI learn, CC) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.3.2
- Mac installer: old copies of the plugin from before the rename (JP8888, ACHTACHT) are now removed automatically, so the AU no longer shows up twice or loads the wrong file.

## 0.3.1
- ACHTACHT is now called YR-1998. Same synth, same sounds - your projects and patches load as before. When you update, delete the old ACHTACHT plugin file, otherwise it shows up twice.
- Four presets have new names (same sounds): Hoover 1998, Acid 1998, Reese 1998, Brass 1998.

## 0.3.0
<!-- no-announce -->
- New look: a deep green body, brass print, brushed aluminium knob caps and a cyan display.

## 0.2.0
<!-- no-announce -->
- JP8888 is now called ACHTACHT. Same synth, same sounds - your projects and patches load as before. When you update, delete the old JP8888 plugin file, otherwise it shows up twice.
- The line under the name now reads VIRTUAL ANALOG SYNTHESIZER.

## 0.1.2
<!-- no-announce -->
- Some presets have new names (same sounds): Hoover 8888, Acid 8888, Reese 8888, Brass 8888.

## 0.1.1
- Larger print on the panel and in the LED lists, easier to read, also on a 1080p screen; long names get a little narrower instead of running into their neighbours.

## 0.1.0

The first JP8888: a synth in the spirit of the Roland JP-8080.

- OSC 1 with SUPER SAW, TRI MOD, NOISE, FEEDBACK OSC, SQUARE, SAW and TRIANGLE (CTRL 1 / CTRL 2 for each); OSC 2 with
  square, saw, triangle and noise, RANGE, FINE, SYNC; RING, X-MOD, BALANCE, a pitch envelope, OSC SHIFT.
- Filter HPF / BPF / LPF at -12 or -24 dB with its own envelope; amp with its envelope; LFO 1 (tri, saw, square, S&H,
  fade, tempo sync) and LFO 2 (to pitch, filter, amp).
- MONO, LEGATO, UNISON, PORTAMENTO; up to 16 voices (10 by default, as on the JP-8080).
- Arpeggio: up, down, up & down, random, as played over 1-4 octaves, 16 beat patterns, host tempo or its own, HOLD.
- Effects: tone (bass, treble), the 13 multi-fx (super chorus, flanger, phasing, twisting, freeze phase, distortion),
  delay (panning and mono, synced or free).
- 46 factory patches: leads, pads, basses, poly, arpeggios, effects.
- Laid out like the JP-8080's front (envelopes, cutoff and resonance on faders) in lavender-blue satin and matt black, with the JP-8080's knobs (fluted skirt, cream cap, printed scales) and big fader caps; the display with the VALUE dial, section zoom (click a section's name), the fader page
  (FADERS), MIDI learn with a right-click, CC 74 moves the cutoff around its knob, the window's size kept.
- Windows (VST3), Mac (VST3, AU, app; with the installer) and Linux (VST3, LV2, app).
