#pragma once
#include "PluginProcessor.h"

// The panel: a photo-style image of the instrument (Resources/UI/panel.jpg), with the parts
// that change drawn on top: the fader caps, the LED and LCD, the wheels and pressed keys.
class FriizEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FriizEditor (FriizProcessor&);
    ~FriizEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    enum class Drag { none, volume, data, pitch, mod, key };

    void timerCallback() override;
    juce::Point<float> toPanel (juce::Point<float>) const;
    juce::Rectangle<float> toScreen (juce::Rectangle<float>) const;
    int keyAt (juce::Point<float>) const;
    int whiteNote (int i) const;
    void pressButton (const juce::String& id);
    void showMessage (const juce::String& line1, const juce::String& line2);
    void drawFader (juce::Graphics&, const std::array<float, 4>& slot, float value);
    void drawWheel (juce::Graphics&, const std::array<float, 4>& slot, float value);

    FriizProcessor& processor;
    juce::Image panel;
    juce::Typeface::Ptr lcdFont;
    juce::ComponentBoundsConstrainer constrainer;

    Drag drag = Drag::none;
    int heldKey = -1;
    float dataEntry = 0.0f;
    float dragStartValue = 0.0f;
    juce::String pressedButton;
    std::array<int, 64> blackNotes {};

    juce::String messageLine1, messageLine2;
    juce::uint32 messageUntil = 0;
    int shownVoice = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FriizEditor)
};
