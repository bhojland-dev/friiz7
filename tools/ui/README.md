# The panel (photo-style UI)

The plugin's panel is an image of the design, plus the parts that move, drawn on top in code
(`Source/PluginEditor.cpp`): the fader caps, the LED and LCD text, the wheels, pressed keys and
the cartridges (the tray, their labels and the insert animation).

- `panel.html` is the *Version02* board of the Friiz7 design canvas, made static: its
  repeated parts (keys, buttons, algorithm chart) are filled in by a small script. Parts drawn
  by the plugin have the class `dyn` (hidden) or are left empty, and every control the plugin
  needs to find has a `data-g` name.
- `render-assets.js` opens it in Chromium and makes
  - `Resources/UI/panel.jpg` (the whole instrument at 2x),
  - `Resources/UI/cartridge.png` from `cartridge.html` (a blank cartridge; the plugin prints the label),
  - `Source/PanelGeometry.h` (where each slider, button, display, wheel, key, the cartridge slot
    and the cartridge's label are).

Run it again when the design changes, then build the plugin:

```
node tools/ui/render-assets.js
```

Fonts used only for rendering: Michroma and VT323 (OFL, see `OFL-*.txt`), Barlow Condensed (OFL).
