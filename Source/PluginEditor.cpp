#include "PluginEditor.h"
#include "PanelGeometry.h"
#include "Presets.h"
#include "BinaryData.h"

namespace g = friiz::geometry;

namespace
{
    juce::Rectangle<float> rect (const std::array<float, 4>& r) { return { r[0], r[1], r[2], r[3] }; }
    constexpr int lowestNote = 36;   // C1: the 61 keys go C1..C6
    constexpr std::array<int, 7> whiteSteps { 0, 2, 4, 5, 7, 9, 11 };
}

FriizEditor::FriizEditor (FriizProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    panel = juce::ImageCache::getFromMemory (BinaryData::panel_jpg, BinaryData::panel_jpgSize);
    lcdFont = juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize);

    // Black keys follow C, D, F, G and A.
    int b = 0;
    for (int i = 0; i < 35 && b < (int) g::blackKeys.size(); ++i)
        if (i % 7 != 2 && i % 7 != 6)
            blackNotes[(size_t) b++] = whiteNote (i) + 1;

    constrainer.setFixedAspectRatio (g::width / g::height);
    constrainer.setSizeLimits (760, (int) (760 * g::height / g::width), 2280, (int) (2280 * g::height / g::width));
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (1216, (int) std::round (1216 * g::height / g::width));
    startTimerHz (30);
}

FriizEditor::~FriizEditor() { stopTimer(); }

int FriizEditor::whiteNote (int i) const
{
    return lowestNote + 12 * (i / 7) + whiteSteps[(size_t) (i % 7)];
}

juce::Point<float> FriizEditor::toPanel (juce::Point<float> p) const
{
    const float s = (float) getWidth() / g::width;
    return p / s;
}

juce::Rectangle<float> FriizEditor::toScreen (juce::Rectangle<float> r) const
{
    const float s = (float) getWidth() / g::width;
    return { r.getX() * s, r.getY() * s, r.getWidth() * s, r.getHeight() * s };
}

void FriizEditor::resized() {}

void FriizEditor::timerCallback()
{
    if (processor.currentVoice.load() != shownVoice)
        shownVoice = processor.currentVoice.load();
    repaint();
}

void FriizEditor::showMessage (const juce::String& line1, const juce::String& line2)
{
    messageLine1 = line1;
    messageLine2 = line2;
    messageUntil = juce::Time::getMillisecondCounter() + 2500;
}

// ---------------------------------------------------------------------------- drawing
void FriizEditor::drawFader (juce::Graphics& gr, const std::array<float, 4>& slot, float value)
{
    const auto s = rect (slot);
    const float capW = 28.0f, capH = 20.0f;
    const float travel = s.getHeight() - 8.0f;
    const float cy = s.getBottom() - 4.0f - value * travel;
    auto cap = toScreen ({ s.getCentreX() - capW / 2, cy - capH / 2, capW, capH });

    gr.setColour (juce::Colours::black.withAlpha (0.55f));
    gr.fillRoundedRectangle (cap.translated (cap.getWidth() * 0.12f, cap.getHeight() * 0.3f), 2.0f);
    juce::ColourGradient body (juce::Colour (0xff4d4d4d), cap.getX(), cap.getY(), juce::Colour (0xff0e0e0e), cap.getX(), cap.getBottom(), false);
    body.addColour (0.35, juce::Colour (0xff262626));
    body.addColour (0.5, juce::Colour (0xff141414));
    body.addColour (0.53, juce::Colour (0xff333333));
    gr.setGradientFill (body);
    gr.fillRoundedRectangle (cap, 2.0f);
    gr.setColour (juce::Colours::white.withAlpha (0.3f));
    gr.drawHorizontalLine ((int) cap.getY(), cap.getX() + 1, cap.getRight() - 1);
    gr.setColour (juce::Colour (0xffeee8dc));
    gr.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - cap.getWidth() * 0.15f, cap.getHeight() * 0.1f));
}

void FriizEditor::drawWheel (juce::Graphics& gr, const std::array<float, 4>& slot, float value)
{
    // value -1..1; ridges scroll with it.
    auto r = toScreen (rect (slot).reduced (5.0f, 6.0f));
    gr.saveState();
    gr.reduceClipRegion (r.toNearestInt());
    gr.setColour (juce::Colour (0xff121212));
    gr.fillRoundedRectangle (r, 3.0f);
    const float step = r.getHeight() / 18.0f;
    const float offset = std::fmod (value * r.getHeight() * 0.5f + 100.0f * step, step);
    for (float y = r.getY() - step + offset; y < r.getBottom(); y += step)
    {
        gr.setColour (juce::Colour (0xff3a3a3a));
        gr.fillRect (r.getX(), y, r.getWidth(), step * 0.25f);
    }
    // Light from above, dark at both ends (the wheel's roundness).
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.8f), r.getX(), r.getY(),
                                juce::Colours::black.withAlpha (0.8f), r.getX(), r.getBottom(), false);
    shade.addColour (0.5, juce::Colours::transparentBlack);
    gr.setGradientFill (shade);
    gr.fillRect (r);
    gr.setColour (juce::Colours::white.withAlpha (0.12f));
    gr.fillRect (r.withWidth (r.getWidth() * 0.18f));
    // Centre mark.
    const float cy = r.getCentreY() - value * r.getHeight() * 0.35f;
    gr.setColour (juce::Colour (0xffd9d4cc).withAlpha (0.8f));
    gr.fillRect (r.getX(), cy - 1.0f, r.getWidth(), 2.0f);
    gr.restoreState();
}

void FriizEditor::paint (juce::Graphics& gr)
{
    gr.fillAll (juce::Colour (0xff0c0a09));
    gr.drawImage (panel, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    const float s = (float) getWidth() / g::width;

    // Pressed panel button: the membrane dips a little darker.
    auto darken = [&] (const std::array<float, 4>& r)
    {
        gr.setColour (juce::Colours::black.withAlpha (0.35f));
        gr.fillRect (toScreen (rect (r)));
    };
    if (pressedButton == "no") darken (g::noButton);
    if (pressedButton == "yes") darken (g::yesButton);
    for (int i = 0; i < 8; ++i) if (pressedButton == "mode" + juce::String (i)) darken (g::modeButtons[(size_t) i]);
    for (int i = 0; i < 32; ++i) if (pressedButton == "voice" + juce::String (i)) darken (g::voiceButtons[(size_t) i]);

    // Faders.
    drawFader (gr, g::volumeSlot, *processor.state.getRawParameterValue ("volume"));
    drawFader (gr, g::dataSlot, dataEntry);

    // LED: voice number.
    const int voice = processor.currentVoice.load();
    auto led = toScreen (rect (g::led));
    gr.setFont (juce::FontOptions (lcdFont).withHeight (led.getHeight() * 0.95f));
    const auto ledText = juce::String (voice + 1).paddedLeft ('0', 2);
    gr.setColour (juce::Colour (0x40ff3b30));
    gr.drawText ("88", led, juce::Justification::centred);
    for (int i = 3; i >= 1; --i)
    {
        gr.setColour (juce::Colour (0xffff3b30).withAlpha (0.12f));
        gr.drawText (ledText, led.translated ((float) i * 0.6f * s, 0), juce::Justification::centred);
        gr.drawText (ledText, led.translated ((float) -i * 0.6f * s, 0), juce::Justification::centred);
    }
    gr.setColour (juce::Colour (0xffff4a3d));
    gr.drawText (ledText, led, juce::Justification::centred);

    // LCD: two lines of 16 characters.
    auto lcd = toScreen (rect (g::lcd)).reduced (8.0f * s, 4.0f * s);
    juce::String l1 = "INTERNAL VOICE";
    juce::String l2 = "INT" + juce::String (voice + 1).paddedLeft (' ', 2) + " "
                    + juce::String (friiz::internalVoices()[(size_t) voice].name);
    if (juce::Time::getMillisecondCounter() < messageUntil) { l1 = messageLine1; l2 = messageLine2; }
    gr.setFont (juce::FontOptions (lcdFont).withHeight (lcd.getHeight() * 0.5f));
    gr.setColour (juce::Colour (0xff1b1f14).withAlpha (0.18f));
    gr.drawText (l1, lcd.removeFromTop (lcd.getHeight() / 2).translated (1.2f * s, 1.2f * s), juce::Justification::centredLeft);
    lcd = toScreen (rect (g::lcd)).reduced (8.0f * s, 4.0f * s);
    gr.drawText (l2, lcd.removeFromBottom (lcd.getHeight() / 2).translated (1.2f * s, 1.2f * s), juce::Justification::centredLeft);
    lcd = toScreen (rect (g::lcd)).reduced (8.0f * s, 4.0f * s);
    gr.setColour (juce::Colour (0xff1b1f14));
    gr.drawText (l1, lcd.removeFromTop (lcd.getHeight() / 2), juce::Justification::centredLeft);
    gr.drawText (l2, lcd, juce::Justification::centredLeft);

    // Wheels.
    drawWheel (gr, g::pitchWheel, processor.uiPitchBend.load());
    drawWheel (gr, g::modWheel, processor.uiModWheel.load() * 2.0f - 1.0f);

    // Pressed keys (from the host's MIDI or the mouse).
    for (int i = 0; i < (int) g::whiteKeys.size(); ++i)
        if (processor.keyboardState.isNoteOnForChannels (0xffff, whiteNote (i)))
        {
            auto k = toScreen (rect (g::whiteKeys[(size_t) i]));
            juce::ColourGradient pg (juce::Colour (0x30000000), k.getX(), k.getY(), juce::Colour (0x10000000), k.getX(), k.getBottom(), false);
            gr.setGradientFill (pg);
            gr.fillRect (k);
            gr.setColour (juce::Colour (0x2860c8ff));
            gr.fillRect (k.removeFromBottom (k.getHeight() * 0.08f));
        }
    for (int i = 0; i < (int) g::blackKeys.size(); ++i)
        if (processor.keyboardState.isNoteOnForChannels (0xffff, blackNotes[(size_t) i]))
        {
            auto k = toScreen (rect (g::blackKeys[(size_t) i]));
            gr.setColour (juce::Colours::white.withAlpha (0.08f));
            gr.fillRect (k);
        }
}

// ---------------------------------------------------------------------------- mouse
int FriizEditor::keyAt (juce::Point<float> p) const
{
    for (int i = 0; i < (int) g::blackKeys.size(); ++i)
        if (rect (g::blackKeys[(size_t) i]).contains (p)) return blackNotes[(size_t) i];
    for (int i = 0; i < (int) g::whiteKeys.size(); ++i)
        if (rect (g::whiteKeys[(size_t) i]).contains (p)) return whiteNote (i);
    return -1;
}

void FriizEditor::pressButton (const juce::String& id)
{
    pressedButton = id;
    if (id.startsWith ("voice"))
    {
        processor.setCurrentProgram (id.substring (5).getIntValue());
        return;
    }
    static const char* modeNames[8] = { "STORE", "MEMORY PROTECT", "MEMORY PROTECT", "OPERATOR SELECT",
                                        "EDIT", "INTERNAL VOICE", "CARTRIDGE VOICE", "FUNCTION" };
    if (id == "mode5") { messageUntil = 0; return; }                       // back to the internal voices
    if (id == "mode6") { showMessage ("CARTRIDGE VOICE", "NO CARTRIDGE"); return; }
    if (id.startsWith ("mode")) { showMessage (modeNames[id.substring (4).getIntValue()], "COMES IN V0.2"); return; }
}

void FriizEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = toPanel (e.position);
    auto near = [&] (const std::array<float, 4>& r, float grow) { return rect (r).expanded (grow).contains (p); };

    if (near (g::volumeSlot, 16.0f)) { drag = Drag::volume; dragStartValue = *processor.state.getRawParameterValue ("volume"); processor.state.getParameter ("volume")->beginChangeGesture(); return; }
    if (near (g::dataSlot, 16.0f))   { drag = Drag::data; dragStartValue = dataEntry; return; }
    if (near (g::pitchWheel, 4.0f))  { drag = Drag::pitch; return; }
    if (near (g::modWheel, 4.0f))    { drag = Drag::mod; dragStartValue = processor.uiModWheel.load(); return; }

    if (near (g::noButton, 2.0f))  { pressButton ("no"); return; }
    if (near (g::yesButton, 2.0f)) { pressButton ("yes"); return; }
    for (int i = 0; i < 8; ++i) if (near (g::modeButtons[(size_t) i], 2.0f)) { pressButton ("mode" + juce::String (i)); return; }
    for (int i = 0; i < 32; ++i) if (near (g::voiceButtons[(size_t) i], 3.0f)) { pressButton ("voice" + juce::String (i)); return; }

    const int key = keyAt (p);
    if (key >= 0)
    {
        drag = Drag::key;
        heldKey = key;
        const auto k = rect (g::keys);
        const float vel = juce::jlimit (0.3f, 1.0f, 0.4f + 0.6f * (p.y - k.getY()) / k.getHeight());
        processor.keyboardState.noteOn (1, key, vel);
    }
}

void FriizEditor::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = (float) -e.getDistanceFromDragStartY() / (getWidth() / g::width);
    switch (drag)
    {
        case Drag::volume:
        {
            const float v = juce::jlimit (0.0f, 1.0f, dragStartValue + dy / (g::volumeSlot[3] - 8.0f));
            processor.state.getParameter ("volume")->setValueNotifyingHost (v);
            break;
        }
        case Drag::data: dataEntry = juce::jlimit (0.0f, 1.0f, dragStartValue + dy / (g::dataSlot[3] - 8.0f)); break;
        case Drag::pitch: processor.uiPitchBend = juce::jlimit (-1.0f, 1.0f, dy / (g::pitchWheel[3] * 0.5f)); break;
        case Drag::mod: processor.uiModWheel = juce::jlimit (0.0f, 1.0f, dragStartValue + dy / g::modWheel[3]); break;
        case Drag::key:
        {
            const int key = keyAt (toPanel (e.position));
            if (key != heldKey)
            {
                if (heldKey >= 0) processor.keyboardState.noteOff (1, heldKey, 0.0f);
                heldKey = key;
                if (key >= 0) processor.keyboardState.noteOn (1, key, 0.8f);
            }
            break;
        }
        case Drag::none: break;
    }
    repaint();
}

void FriizEditor::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::volume) processor.state.getParameter ("volume")->endChangeGesture();
    if (drag == Drag::pitch) processor.uiPitchBend = 0.0f;   // the pitch wheel springs back
    if (drag == Drag::key && heldKey >= 0) processor.keyboardState.noteOff (1, heldKey, 0.0f);
    drag = Drag::none;
    heldKey = -1;
    pressedButton.clear();
    repaint();
}
