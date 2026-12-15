#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "FmEngine.h"

class FriizProcessor : public juce::AudioProcessor
{
public:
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

    // The 32 internal voices are the host's programs.
    int getNumPrograms() override { return 32; }
    int getCurrentProgram() override { return currentVoice.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboardState;   // on-screen keyboard
    std::atomic<float> uiPitchBend { 0.0f }; // on-screen pitch wheel, -1..1
    std::atomic<float> uiModWheel { 0.0f };  // on-screen modulation wheel, 0..1
    std::atomic<int> currentVoice { 0 };

private:
    friiz::Engine engine;
    std::atomic<float>* volume = nullptr;
    int engineVoice = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FriizProcessor)
};
