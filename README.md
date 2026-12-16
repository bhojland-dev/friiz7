# Friiz7

![Friiz7](docs/friiz7.jpg)

Friiz7 is a six-operator FM synthesizer for the Mac (Audio Unit, VST3 and a standalone app),
modelled on the classic 1983 digital FM synthesizer: the same 32 algorithms, envelopes and LFO,
16 voices, a photo-style panel seen from above, four ROM cartridges with 128 more voices,
loading and saving 32-voice .syx banks, and full voice editing from the panel. It is the sibling of
[Briiz](https://github.com/bhojland-dev/briiz-download).

**Download page:** https://github.com/bhojland-dev/friiz7-download (its content lives in
[`download-page/`](download-page) here and is copied there by CI).

## The 32 internal voices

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

## The cartridges

The four ROM cartridges are programmed in `Source/Cartridges.cpp`. How to use them and how to
edit voices: see the [download page](download-page/README.md).

<details><summary><b>ROM 1: Keys & Mallets</b></summary>

| | | | |
|---|---|---|---|
| 1 Bright EP | 9 Toy Piano | 17 Dulcimer | 25 Perc Organ |
| 2 Mellow EP | 10 Celeste | 18 Funk Clav | 26 Jazz Organ |
| 3 Tine EP | 11 Music Box | 19 Harpsi 8+4 | 27 Accordion |
| 4 Reed EP | 12 Glocken | 20 Harp | 28 Church Bel |
| 5 Dyno EP | 13 Xylophone | 21 Steel Gtr | 29 Gamelan |
| 6 Phaser EP | 14 Soft Vibes | 22 12 String | 30 Crystal |
| 7 Concert GP | 15 Kalimba | 23 Sitar | 31 EP Pad |
| 8 Upright Pn | 16 Balafon | 24 Banjo | 32 Bell Piano |

</details>

<details><summary><b>ROM 2: Brass & Strings</b></summary>

| | | | |
|---|---|---|---|
| 1 Brass Sect | 9 Brass Swel | 17 Trem Strng | 25 Piccolo |
| 2 Trumpet | 10 Fanfare | 18 Poly Strng | 26 Horn+Str |
| 3 Mute Trpt | 11 Poly Brass | 19 Hi Strings | 27 Str+Choir |
| 4 Trombone | 12 Soft Brass | 20 Lo Strings | 28 Orch Hit |
| 5 French Hrn | 13 Violin | 21 Oboe | 29 Tutti |
| 6 Tuba | 14 Cello | 22 Clarinet | 30 Bowed Bell |
| 7 Alto Sax | 15 Pizzicato | 23 Bassoon | 31 Slow Ensem |
| 8 Tenor Sax | 16 Ensemble | 24 Pan Flute | 32 Big Horns |

</details>

<details><summary><b>ROM 3: Bass & Lead</b></summary>

| | | | |
|---|---|---|---|
| 1 Punch Bass | 9 Digi Bass | 17 Overdrive | 25 Brass Lead |
| 2 Synth Bass | 10 Octavebass | 18 Saw Lead | 26 Chime Lead |
| 3 Pick Bass | 11 Drive Bass | 19 Square Ld | 27 Bell Lead |
| 4 Fingr Bass | 12 Seq Bass | 20 Sync Lead | 28 Voice Lead |
| 5 Funk Bass | 13 Fretless | 21 Fat Lead | 29 Power Lead |
| 6 Rubberbass | 14 Clean Gtr | 22 Fuzz Lead | 30 Porta Lead |
| 7 Sub Bass | 15 Muted Gtr | 23 Soft Lead | 31 Wah Lead |
| 8 Wow Bass | 16 Funk Gtr | 24 Whistle | 32 Space Lead |

</details>

<details><summary><b>ROM 4: Pads & Effects</b></summary>

| | | | |
|---|---|---|---|
| 1 Warm Pad | 9 Snowfall | 17 Blizzard | 25 Tweets |
| 2 Glass Pad | 10 Glacier | 18 Thunder | 26 Gong |
| 3 Dream Pad | 11 Breath Pad | 19 Rain Drops | 27 Kick Drum |
| 4 Sweep Pad | 12 String Pad | 20 Ocean | 28 Snare |
| 5 Vox Pad | 13 Bell Pad | 21 Laser | 29 Tom Toms |
| 6 Halo Pad | 14 Space Pad | 22 Chopper | 30 Hi Hat |
| 7 Polar Pad | 15 Dark Pad | 23 Space Ship | 31 Cowbell |
| 8 Aurora | 16 Shimmer | 24 Alien | 32 Stardust |

</details>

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

The sound engine test plays all 32 internal and 128 cartridge voices, checks the .syx format,
mono and portamento, and writes two demo WAVs:
`build/Friiz7RenderTest_artefacts/Release/Friiz7RenderTest friiz7-demo.wav friiz7-cartridges.wav`.

The panel image comes from the design: `node tools/ui/render-assets.js` (see tools/ui/README.md).

## Licence and fonts

Friiz7 uses [JUCE](https://juce.com). The panel uses the fonts VT323, Michroma and Barlow
Condensed, all under the SIL Open Font License (see `Resources/Fonts` and `tools/ui`).
Friiz7 is an independent product and is not affiliated with any synthesizer manufacturer.
