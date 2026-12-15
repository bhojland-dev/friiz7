<p align="center"><img src="docs/icon.png" width="120" alt="Friiz7"></p>

<h1 align="center">Friiz7</h1>

<p align="center">A six-operator FM synthesizer in classic 80s digital style, for Mac, as AU, VST3 and a standalone app.</p>

<p align="center"><a href="https://github.com/bhojland-dev/friiz7/releases/latest/download/Friiz7-Installer.pkg"><b>⬇&nbsp;&nbsp;Download Friiz7 for Mac</b></a></p>

<p align="center"><img src="docs/friiz7.jpg" alt="Friiz7"></p>

<p align="center">🔊&nbsp;&nbsp;<a href="https://github.com/bhojland-dev/friiz7/releases/latest/download/Friiz7-Demo.m4a"><b>Hear Friiz7</b></a>: all 32 voices in under two minutes.</p>

Runs on macOS 11 or later, on both Apple Silicon and Intel Macs.
[What's new and earlier versions](https://github.com/bhojland-dev/friiz7/releases).

Friiz7 is modelled on the classic 1983 digital FM synthesizer: the same 32 algorithms, envelopes
and LFO, 16 voices, and a photo-style panel seen from above. Choose a voice with the 32 green
buttons (or a program change from your music app), play the keys with the mouse or a MIDI
keyboard, and use the pitch and modulation wheels and the volume slider. Editing voices with
EDIT and the data-entry slider comes in a later version. Friiz7 is the sibling of
[Briiz](https://github.com/bhojland-dev/briiz-download).

## How to install

1. Click **Download Friiz7 for Mac** above and double-click the downloaded **Friiz7-Installer.pkg**.
2. The first time, macOS says it cannot verify that the file is free of malware, because Friiz7
   is not signed by Apple. Click **Done** (not "Move to Bin"), and then:
   - Open **System Settings → Privacy & Security**
   - Scroll down to the message about "Friiz7-Installer.pkg" and click **Open Anyway**
   - Enter your password
3. Follow the installer: **Continue → Install**. Under *Customize* you can leave out the AU, the VST3 or the app.
4. Restart your music app and find **Friiz7** among your instruments.

| Part | For | Location |
|---|---|---|
| Audio Unit | GarageBand, Logic Pro, MainStage | `/Library/Audio/Plug-Ins/Components/Friiz7.component` |
| VST3 | Ableton Live, Bitwig, Cubase, Reaper and others | `/Library/Audio/Plug-Ins/VST3/Friiz7.vst3` |
| App | Play without a music app | `/Applications/Friiz7.app` |

**Updating?** Install the new version the same way. Quit your music app completely first (**⌘Q**) and open it again afterwards, so it loads the new version.

**Logic Pro doesn't find it?** Open *Logic Pro → Settings → Plug-in Manager* and click *Reset & Rescan Selection*.

**Uninstall:** delete the three files above.

## The 32 voices

| | | | |
|---|---|---|---|
| 1 Glass EP | 9 Honky Pno | 17 Organ | 25 Steel Drum |
| 2 Ballad EP | 10 Clavi | 18 Pipe Organ | 26 Timpani |
| 3 Big Brass | 11 Harpsicord | 19 Vibes | 27 Choir |
| 4 Brass Stab | 12 Nylon Gtr | 20 Marimba | 28 Chime Pad |
| 5 Strings | 13 Synth Lead | 21 Koto | 29 Ice Bells |
| 6 Slow Strng | 14 Slap Bass | 22 Flute | 30 Frost Pad |
| 7 Orchestra | 15 Solid Bass | 23 Harmonica | 31 Syn Brass |
| 8 FM Piano | 16 Wood Bass | 24 Tube Bells | 32 Storm |

## Build it yourself

Every change is built and tested by GitHub Actions. A new version number in `CMakeLists.txt`
reaching `main` is published as a release automatically, with its notes from `CHANGELOG.md`.

Needs CMake 3.22+ and Xcode's command line tools. JUCE 8.0.4 is fetched automatically.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The sound engine test plays all 32 voices and writes a demo WAV:
`build/Friiz7RenderTest_artefacts/Release/Friiz7RenderTest friiz7-demo.wav`.

The panel image comes from the design: `node tools/ui/render-assets.js` (see tools/ui/README.md).

## Licence and fonts

Friiz7 uses [JUCE](https://juce.com). The panel uses the fonts VT323, Michroma and Barlow
Condensed, all under the SIL Open Font License (see `Resources/Fonts` and `tools/ui`).
Friiz7 is an independent product and is not affiliated with any synthesizer manufacturer.
