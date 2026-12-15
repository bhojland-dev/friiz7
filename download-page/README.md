<p align="center"><img src="docs/icon.png" width="120" alt="Friiz7"></p>

<h1 align="center">Friiz7</h1>

<p align="center">A six-operator FM synthesizer in classic 80s digital style, for Mac, as AU, VST3 and a standalone app.</p>

<p align="center"><a href="https://github.com/bhojland-dev/friiz7-download/releases/latest/download/Friiz7-Installer.pkg"><b>⬇&nbsp;&nbsp;Download Friiz7 for Mac</b></a></p>

<p align="center"><img src="docs/friiz7.jpg" alt="Friiz7"></p>

<p align="center">🔊&nbsp;&nbsp;<a href="https://github.com/bhojland-dev/friiz7-download/releases/latest/download/Friiz7-Demo.m4a"><b>Hear Friiz7</b></a>: the 32 internal voices in under two minutes.<br>
🔊&nbsp;&nbsp;<a href="https://github.com/bhojland-dev/friiz7-download/releases/latest/download/Friiz7-Cartridges.m4a"><b>Hear the cartridges</b></a>: 128 more voices in about three and a half minutes.</p>

Runs on macOS 11 or later, on both Apple Silicon and Intel Macs.
[What's new and earlier versions](https://github.com/bhojland-dev/friiz7-download/releases).

Friiz7 is modelled on the classic 1983 digital FM synthesizer: the same 32 algorithms, envelopes
and LFO, 16 voices, and a photo-style panel seen from above. Choose a voice with the 32 green
buttons (or a program change from your music app), play the keys with the mouse or a MIDI
keyboard, and use the pitch and modulation wheels and the volume slider. Put in one of four
cartridges for 128 more voices, load your own sound banks, and edit every sound like on the
original. Friiz7 is the sibling of [Briiz](https://github.com/bhojland-dev/briiz-download).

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

## Cartridges

<p align="center"><img src="docs/cartridges.gif" alt="A cartridge sliding into Friiz7's cartridge slot"></p>

Friiz7 comes with four cartridges of 32 voices each. Click the **cartridge slot** at the top right
(or **MEMORY CARTRIDGE** while the slot is empty), pick a cartridge, and it slides into the slot. The 32 buttons now play
the cartridge's voices; **MEMORY INTERNAL** takes you back to the internal ones, and **EJECT** in
the cartridge tray takes the cartridge out.

**Your own .syx file** loads any 32-voice bank made for the classic 1983 FM synthesizer: thousands
of them are free on the internet. To keep voices from a cartridge, choose **FUNCTION** and
button 13 (**LOAD CART TO MEM**) to copy all 32 into the internal memory.

## Make your own sounds

1. Choose a voice and press **EDIT/COMPARE**.
2. Press one of the 32 buttons to choose what to change: the white names above the buttons
   (algorithm, feedback, LFO, and for each operator its frequency, envelope, level and more).
   Buttons 1 to 6 switch the six operators on and off, and **OPERATOR SELECT** chooses which
   operator you are editing.
3. Change the value with the **DATA ENTRY** slider, or one step at a time with **NO** and **YES**.
   Press **EDIT/COMPARE** again to hear the stored voice and compare.
4. Button 32 names the voice: press it again to move to the next letter.
5. To keep the sound, press **STORE** and then the number button where it should go. It replaces
   the internal voice in that place. To guard the internal voices, press **MEM PROTECT INTERNAL**
   and then **YES** (**NO** turns the protection off again).

**FUNCTION** gives the settings printed in orange below the buttons: master tune, poly or mono,
pitch-bend range, portamento, what the mod wheel, foot controller, breath controller and
aftertouch do, and button 12 (**SAVE MEM TO FILE**) to save your 32 internal voices as a .syx file.

Your stored voices, the cartridge in the slot and the voice you are editing are saved with your
music project, so a song sounds the same when you open it again.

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

## The cartridge voices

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

Friiz7 is an independent product and is not affiliated with any synthesizer manufacturer.
