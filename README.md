# Friiz7

![Friiz7](docs/friiz7.jpg)

Friiz7 is a six-operator FM synthesizer for the Mac (Audio Unit, VST3 and a standalone app),
modelled on the classic 1983 digital FM synthesizer: the same 32 algorithms, envelopes and LFO,
16 voices, and a photo-style panel seen from above. It is the sibling of
[Briiz](https://github.com/bhojland-dev/briiz-download).

**Download page:** https://github.com/bhojland-dev/friiz7-download (its content lives in
[`download-page/`](download-page) here and is copied there by CI).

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

Every change is built and tested by GitHub Actions (the *Friiz7-macOS* download on the Actions
page). On `main`, CI also copies `download-page/` to the download page, and the first time a new
version number in `CMakeLists.txt` reaches `main` it is published there as a release, with its
notes from `CHANGELOG.md` (`tools/release/publish.sh`, needs the secret `DOWNLOAD_REPO_TOKEN`).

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
