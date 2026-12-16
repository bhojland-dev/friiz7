# Changelog

## 0.2.0

Cartridges and voice editing.

- Four ROM cartridges with 128 new voices: Keys & Mallets, Brass & Strings, Bass & Lead, and
  Pads & Effects. Click the cartridge slot, pick a cartridge and watch it slide into the slot.
  MEMORY CARTRIDGE and MEMORY INTERNAL switch between the cartridge's and the internal voices.
- Load your own 32-voice banks (.syx files in the classic 1983 format) as a cartridge, and save
  the 32 internal voices as a .syx file (FUNCTION, button 12).
- Edit every voice like on the original: press EDIT, choose a parameter with the 32 buttons and
  change it with the data-entry slider or NO/YES. Switch operators on and off, compare with the
  stored voice (EDIT/COMPARE), name the voice, and STORE it in one of the 32 internal places.
  VOICE INIT starts from scratch and EDIT RECALL brings back the last edit.
- FUNCTION settings: master tune, poly or mono, pitch-bend range and steps, portamento (fingered or
  full time, glissando), and what the mod wheel, foot controller, breath controller and
  aftertouch do (pitch, volume and brightness).
- Your stored voices, the cartridge in the slot, the voice you are editing and the function
  settings are saved with your music project.
- The installer no longer stops at "Select a Destination" with "You cannot install Friiz7 in
  this location".

## 0.1.1

Fuller, more authentic sound.

- The sound engine now follows the original hardware much more closely: modulators are twice
  as strong (brighter, punchier tones), envelopes decay at the original speeds (they were far
  too fast, so sounds died early), velocity works like the original (normal playing no longer
  makes sounds quieter and duller), the LFO runs at the original speeds (vibrato was far too
  slow), and detune is wider on low notes.
- All 32 voices are reprogrammed for the corrected engine, with more detuned doubling and body.

## 0.1.0

The first version of Friiz7.

- Six-operator FM sound engine with 16 voices: 32 algorithms, operator feedback, four-rate envelopes,
  keyboard level and rate scaling, velocity sensitivity, pitch envelope and LFO.
- 32 internal voices: electric pianos, brass, strings, basses, organs, mallets, bells, pads and more.
- Photo-style panel seen from above: choose voices with the 32 buttons, play the keys, use the pitch
  and modulation wheels and the volume slider. The LCD shows the voice name.
- Mac installer (.pkg) with Audio Unit, VST3 and a standalone app.
