# Trinity (VST3)

Original hybrid synth / one-shot sampler plugin (JUCE 6.1.6, C++17), styled after the classic blue-panel
workstation layout. Not affiliated with Korg; contains no Korg samples, artwork or branding.

## Build
GitHub: push this repo, the **Build Trinity VST3** action produces a Windows x64 VST3 artifact.
Local: `cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release`
Copy `Trinity.vst3` to `C:\Program Files\Common Files\VST3`.

## Features
- 16 voices: 2 oscillators (sine/saw/square/tri/noise/organ, band-limited), sample layer, resonant SVF (LP/BP/HP),
  filter + amp ADSR (drag the envelope points), vibrato, velocity, pan
- FX: chorus, ping-pong delay, reverb, 2-band EQ
- 947 named factory presets in five banks (synthesized approximations): Trinity (122), Nord-style (64), Nexus-style (150), Universe X (331, from docs/ catalog), Universe Core (280, hand-authored)
- UNIVERSE tab: pick one of 280 sound sources, then Character (10) x Motion (7) x Space (5) x Articulation (4) = 392,000 deterministic patches, each further varied by a reproducible seed. RANDOMIZE rolls all five plus a new seed; selections are saved with the project.
- One-shots: ONE-SHOTS menu > Set folder. The folder is remembered across sessions. Every subfolder holding
  audio becomes a category in the menu. Drag a folder or a .wav/.flac/.ogg/.mp3 onto the window to set/load.
- Interface: stock 30% zoom, - / + / % buttons top-left, resize handle bottom-right (aspect locked), zoom saved with the project
- Skins (SKIN tab): Black Dragon scaled carbon with moving jewelry/metal scintillation (starbursts, spectral fire),
  Aura Void (glass orbs, pillars, dust, waves), Matrix Green / Red / Cyan / Gold / Violet (distinct glyph sets)

## Free sound sources to drop into your one-shot folder
Freepats, Versilian Community Sample Library (CC0), Sonatina Symphonic Orchestra, Salamander Grand Piano,
Philharmonia Orchestra samples, Freesound (check each license).
