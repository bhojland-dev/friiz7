#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
        return layout;
    }
}

FriizProcessor::FriizProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Friiz7State", createLayout())
{
    volume = state.getRawParameterValue ("volume");
}

bool FriizProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void FriizProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    engineVoice = -1;
    keyboardState.reset();
}

void FriizProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Program changes from MIDI choose one of the 32 voices, as on the original.
    for (const auto m : midi)
        if (m.getMessage().isProgramChange())
            currentVoice = m.getMessage().getProgramChangeNumber() % 32;

    const int wanted = currentVoice.load();
    if (wanted != engineVoice)
    {
        engine.setVoice (friiz::internalVoices()[(size_t) wanted]);
        engineVoice = wanted;
    }

    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    engine.setMasterVolume (volume->load());
    engine.setUiPitchBend (uiPitchBend.load());
    engine.setUiModWheel (uiModWheel.load());
    engine.process (buffer, midi);
}

juce::AudioProcessorEditor* FriizProcessor::createEditor()
{
    return new FriizEditor (*this);
}

void FriizProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, 32))
        return;
    currentVoice = index;
    // Tell the host, so it shows the new program and does not switch it back.
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

const juce::String FriizProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, 32))
        return juce::String (index + 1) + " " + juce::String (friiz::internalVoices()[(size_t) index].name);
    return {};
}

void FriizProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("voice", currentVoice.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void FriizProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentVoice = juce::jlimit (0, 31, (int) tree.getProperty ("voice", 0));
            state.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FriizProcessor();
}
