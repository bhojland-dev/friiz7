#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "FmEngine.h"
#include "Sysex.h"

// Friiz7's memory works like the original's: 32 internal voices you can overwrite (STORE), a
// cartridge slot with 32 more, and an edit buffer that holds the voice being played and edited.
// The panel (message thread) and the audio thread share this data under one short spin lock;
// the audio thread only ever tries the lock and picks up changes on a later block if it is busy.
class FriizProcessor : public juce::AudioProcessor
{
public:
    enum class Memory { internal, cartridge };
    static constexpr int noCartridge = -1;
    static constexpr int fileCartridge = 100;   // a .syx file the user loaded; 0..3 are the ROMs

    FriizProcessor();
    ~FriizProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    // The host's programs are the 32 voices of the memory in use (internal or cartridge).
    int getNumPrograms() override { return 32; }
    int getCurrentProgram() override { return currentVoice.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- Used by the panel (message thread).
    Memory getMemory() const;
    void selectMemory (Memory m);                   // switches and selects the voice with the same number
    int getCartridge() const;                       // noCartridge, 0..3 or fileCartridge
    juce::String getCartridgeName() const;          // the file name for a loaded .syx
    void insertRomCartridge (int index);
    bool insertCartridgeFile (const juce::File& file, juce::String& error);
    void ejectCartridge();
    friiz::sysex::Bank getBank (Memory m) const;

    friiz::VoiceData getEditBuffer() const;
    void editVoice (const std::function<void (friiz::VoiceData&)>& change);   // marks the voice as edited
    bool isEdited() const;
    bool isComparing() const;
    void setComparing (bool shouldCompare);
    uint8_t getOperatorMask() const;                // bit n = OP(n+1) on (EDIT, buttons 1..6)
    void setOperatorMask (uint8_t mask);
    bool editRecall();                              // FUNCTION 9: back to the voice edited before
    void initVoice();                               // FUNCTION 10

    bool isInternalProtected() const;
    void setInternalProtected (bool on);
    bool storeTo (int index);                       // STORE: edit buffer -> internal voice; false if protected
    void loadCartridgeIntoInternal();               // FUNCTION 13
    std::vector<uint8_t> internalBankMessage() const;   // FUNCTION 12: as a .syx file

    friiz::Performance getPerformance() const;
    void setPerformance (const friiz::Performance&);

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboardState;   // on-screen keyboard
    std::atomic<float> uiPitchBend { 0.0f }; // on-screen pitch wheel, -1..1
    std::atomic<float> uiModWheel { 0.0f };  // on-screen modulation wheel, 0..1
    std::atomic<int> currentVoice { 0 };

private:
    using Lock = juce::SpinLock::ScopedLockType;
    using TryLock = juce::SpinLock::ScopedTryLockType;

    const friiz::sysex::Bank& bankLocked() const;
    void selectVoiceLocked (int index);
    friiz::VoiceData engineVoiceLocked() const;
    void changed() { engineDirty = true; }

    friiz::Engine engine;
    std::atomic<float>* volume = nullptr;

    mutable juce::SpinLock lock;
    friiz::sysex::Bank internal {}, cartridgeBank {};
    int cartridge = noCartridge;
    juce::String cartridgeName;
    std::vector<uint8_t> cartridgeFile;              // kept so a project brings its cartridge back
    Memory memory = Memory::internal;
    friiz::VoiceData edit, recall;
    bool edited = false, comparing = false, hasRecall = false, internalProtected = false;
    uint8_t opMask = 0x3f;
    friiz::Performance performance;

    std::atomic<bool> engineDirty { true };
    std::atomic<int> pendingProgram { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FriizProcessor)
};
