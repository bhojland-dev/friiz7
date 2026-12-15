#pragma once
#include "PluginProcessor.h"

// The panel: a photo-style image of the instrument (Resources/UI/panel.jpg), with the parts
// that change drawn on top: the fader caps, the LED and LCD, the wheels, pressed keys and the
// cartridge. The buttons work like the original's: PLAY (choose voices), EDIT (buttons 1..32
// choose a parameter; the data entry slider and NO/YES change it) and FUNCTION.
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
    void mouseMove (const juce::MouseEvent&) override;

    // A value the data entry slider and NO/YES change, and how the LCD shows it.
    struct Param
    {
        juce::String line1;
        int min = 0, max = 0, value = 0;
        std::function<juce::String (int)> show;   // line 2
        std::function<void (int)> set;            // null: nothing to change
    };

private:
    enum class Drag { none, volume, data, pitch, mod, key };
    enum class Mode { play, edit, function };
    enum class Confirm { none, voiceInit, editRecall, loadCartridge };

    void timerCallback() override;
    juce::Point<float> toPanel (juce::Point<float>) const;
    juce::Rectangle<float> toScreen (juce::Rectangle<float>) const;
    int keyAt (juce::Point<float>) const;
    int whiteNote (int i) const;

    // Buttons and parameters.
    void pressButton (const juce::String& id);
    void pressModeButton (int index);
    void pressNumberButton (int index);
    void pressYesNo (bool yes);
    bool currentParam (Param&) const;
    Param editParam (int button, int sub) const;
    Param functionParam (int button) const;
    void setDataEntry (float position);
    void showMessage (const juce::String& line1, const juce::String& line2);
    void lcdLines (juce::String& l1, juce::String& l2, int& cursorPos) const;

    // Cartridges.
    juce::Rectangle<float> trayArea() const;
    juce::Rectangle<float> trayItem (int i) const;
    juce::Rectangle<float> ejectButton() const;
    int trayItemAt (juce::Point<float>) const;
    void chooseTrayItem (int item);
    void startInsert (int cartridge, const juce::File& file);
    void startEject();
    void finishAnimation();
    void loadCartridgeFile();
    void saveInternalToFile();

    // Drawing.
    void drawFader (juce::Graphics&, const std::array<float, 4>& slot, float value);
    void drawWheel (juce::Graphics&, const std::array<float, 4>& slot, float value);
    void drawCartridge (juce::Graphics&, juce::Rectangle<float> area, int cartridge, const juce::String& title, float lift);
    void drawInsertedCartridge (juce::Graphics&);
    void drawTray (juce::Graphics&);
    void drawLcd (juce::Graphics&);

    FriizProcessor& processor;
    juce::Image panel, cartridgeImage;
    juce::Typeface::Ptr lcdFont, labelFont;
    juce::ComponentBoundsConstrainer constrainer;

    Drag drag = Drag::none;
    int heldKey = -1;
    float dataEntry = 0.0f;
    float dragStartValue = 0.0f;
    juce::String pressedButton;
    std::array<int, 64> blackNotes {};

    Mode mode = Mode::play;
    int editButton = -1, editSub = 0, functionButton = -1;
    int selectedOp = 0;
    bool storeArmed = false;
    int protectShown = -1;        // 0 internal, 1 cartridge (MEMORY PROTECT pressed)
    Confirm confirm = Confirm::none;

    juce::String messageLine1, messageLine2;
    juce::uint32 messageUntil = 0;

    // Cartridge tray and animation.
    bool trayOpen = false;
    int trayHover = -1;
    struct Animation
    {
        enum class Kind { none, eject, insert } kind = Kind::none;
        double start = 0.0, length = 1.0;
        int cartridge = FriizProcessor::noCartridge;
        juce::String title;
        juce::File file;
    };
    Animation anim;
    Animation queued;              // an insert waiting for the eject before it
    int shownCartridge = FriizProcessor::noCartridge;   // what sits in the slot on screen
    juce::String shownTitle;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FriizEditor)
};
