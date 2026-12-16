#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "Cartridges.h"

namespace
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
        return layout;
    }

    friiz::sysex::Bank factoryInternal()
    {
        friiz::sysex::Bank b {};
        const auto& v = friiz::internalVoices();
        for (size_t i = 0; i < b.size() && i < v.size(); ++i) b[i] = v[i];
        return b;
    }

    juce::String toBase64 (const std::vector<uint8_t>& bytes)
    {
        return juce::Base64::toBase64 (bytes.data(), bytes.size());
    }

    std::vector<uint8_t> fromBase64 (const juce::String& text)
    {
        juce::MemoryOutputStream out;
        if (! juce::Base64::convertFromBase64 (out, text)) return {};
        const auto* p = static_cast<const uint8_t*> (out.getData());
        return { p, p + out.getDataSize() };
    }

    // FUNCTION settings <-> state properties.
    void writePerformance (juce::ValueTree& t, const friiz::Performance& p)
    {
        t.setProperty ("masterTune", p.masterTune, nullptr);
        t.setProperty ("mono", p.mono, nullptr);
        t.setProperty ("bendRange", p.bendRange, nullptr);
        t.setProperty ("bendStep", p.bendStep, nullptr);
        t.setProperty ("portaFingered", p.portaFingered, nullptr);
        t.setProperty ("glissando", p.glissando, nullptr);
        t.setProperty ("portaTime", p.portaTime, nullptr);
        auto src = [&] (const char* name, const friiz::Performance::Source& s)
        {
            t.setProperty (juce::String (name) + "Range", s.range, nullptr);
            t.setProperty (juce::String (name) + "Assign", (s.pitch ? 1 : 0) | (s.amp ? 2 : 0) | (s.egBias ? 4 : 0), nullptr);
        };
        src ("modWheel", p.modWheel); src ("foot", p.foot); src ("breath", p.breath); src ("aftertouch", p.aftertouch);
    }

    friiz::Performance readPerformance (const juce::ValueTree& t)
    {
        friiz::Performance p;
        p.masterTune = juce::jlimit (0, 127, (int) t.getProperty ("masterTune", p.masterTune));
        p.mono = (bool) t.getProperty ("mono", p.mono);
        p.bendRange = juce::jlimit (0, 12, (int) t.getProperty ("bendRange", p.bendRange));
        p.bendStep = juce::jlimit (0, 12, (int) t.getProperty ("bendStep", p.bendStep));
        p.portaFingered = (bool) t.getProperty ("portaFingered", p.portaFingered);
        p.glissando = (bool) t.getProperty ("glissando", p.glissando);
        p.portaTime = juce::jlimit (0, 99, (int) t.getProperty ("portaTime", p.portaTime));
        auto src = [&] (const char* name, friiz::Performance::Source& s)
        {
            s.range = juce::jlimit (0, 99, (int) t.getProperty (juce::String (name) + "Range", s.range));
            const int a = (int) t.getProperty (juce::String (name) + "Assign", (s.pitch ? 1 : 0) | (s.amp ? 2 : 0) | (s.egBias ? 4 : 0));
            s.pitch = (a & 1) != 0; s.amp = (a & 2) != 0; s.egBias = (a & 4) != 0;
        };
        src ("modWheel", p.modWheel); src ("foot", p.foot); src ("breath", p.breath); src ("aftertouch", p.aftertouch);
        return p;
    }
}

FriizProcessor::FriizProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Friiz7State", createLayout())
{
    volume = state.getRawParameterValue ("volume");
    internal = factoryInternal();
    edit = internal[0];
}

bool FriizProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void FriizProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    engineDirty = true;
    keyboardState.reset();
}

void FriizProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Program changes from MIDI choose one of the 32 voices, as on the original.
    for (const auto m : midi)
        if (m.getMessage().isProgramChange())
            pendingProgram = m.getMessage().getProgramChangeNumber() % 32;

    if (pendingProgram.load() >= 0 || engineDirty.load())
    {
        const TryLock l (lock);
        if (l.isLocked())
        {
            if (pendingProgram.load() >= 0) selectVoiceLocked (pendingProgram.exchange (-1));
            engine.setVoice (engineVoiceLocked());
            engine.setPerformance (performance);
            engineDirty = false;
        }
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

// ---------------------------------------------------------------------------- memory
const friiz::sysex::Bank& FriizProcessor::bankLocked() const
{
    return memory == Memory::cartridge && cartridge != noCartridge ? cartridgeBank : internal;
}

void FriizProcessor::selectVoiceLocked (int index)
{
    index = juce::jlimit (0, 31, index);
    if (edited) { recall = edit; hasRecall = true; }
    edit = bankLocked()[(size_t) index];
    edited = comparing = false;
    opMask = 0x3f;
    currentVoice = index;
    changed();
}

friiz::VoiceData FriizProcessor::engineVoiceLocked() const
{
    auto v = comparing ? bankLocked()[(size_t) currentVoice.load()] : edit;
    for (int i = 0; i < 6; ++i)
        if (((opMask >> i) & 1) == 0 && ! comparing) v.op[(size_t) i].outputLevel = 0;
    return v;
}

void FriizProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, 32))
        return;
    {
        const Lock l (lock);
        selectVoiceLocked (index);
    }
    // Tell the host, so it shows the new program and does not switch it back.
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

const juce::String FriizProcessor::getProgramName (int index)
{
    if (! juce::isPositiveAndBelow (index, 32)) return {};
    const Lock l (lock);
    const auto prefix = memory == Memory::cartridge && cartridge != noCartridge ? "C" : "";
    return prefix + juce::String (index + 1) + " " + juce::String (bankLocked()[(size_t) index].name);
}

FriizProcessor::Memory FriizProcessor::getMemory() const { const Lock l (lock); return memory; }

void FriizProcessor::selectMemory (Memory m)
{
    {
        const Lock l (lock);
        if (m == Memory::cartridge && cartridge == noCartridge) return;
        memory = m;
        selectVoiceLocked (currentVoice.load());
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

int FriizProcessor::getCartridge() const { const Lock l (lock); return cartridge; }
juce::String FriizProcessor::getCartridgeName() const { const Lock l (lock); return cartridgeName; }

void FriizProcessor::insertRomCartridge (int index)
{
    const auto& rom = friiz::romCartridges()[(size_t) juce::jlimit (0, friiz::numRomCartridges - 1, index)];
    {
        const Lock l (lock);
        cartridge = index;
        cartridgeName = rom.title;
        cartridgeBank = rom.voices;
        cartridgeFile.clear();
        memory = Memory::cartridge;
        selectVoiceLocked (0);
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

bool FriizProcessor::insertCartridgeFile (const juce::File& file, juce::String& error)
{
    juce::MemoryBlock data;
    if (file.getSize() > 1024 * 1024 || ! file.loadFileAsData (data))
    {
        error = "CANNOT READ FILE";
        return false;
    }
    friiz::sysex::Bank bank {};
    std::string err;
    if (! friiz::sysex::readBank (static_cast<const uint8_t*> (data.getData()), data.getSize(), bank, err))
    {
        error = err;
        return false;
    }
    {
        const Lock l (lock);
        cartridge = fileCartridge;
        cartridgeName = file.getFileNameWithoutExtension().toUpperCase();
        cartridgeBank = bank;
        cartridgeFile = friiz::sysex::makeBankMessage (bank);
        memory = Memory::cartridge;
        selectVoiceLocked (0);
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
    return true;
}

void FriizProcessor::ejectCartridge()
{
    {
        const Lock l (lock);
        const bool wasPlaying = memory == Memory::cartridge;
        cartridge = noCartridge;
        cartridgeName.clear();
        cartridgeFile.clear();
        memory = Memory::internal;
        if (wasPlaying) selectVoiceLocked (currentVoice.load());
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

friiz::sysex::Bank FriizProcessor::getBank (Memory m) const
{
    const Lock l (lock);
    return m == Memory::cartridge && cartridge != noCartridge ? cartridgeBank : internal;
}

// ---------------------------------------------------------------------------- editing
friiz::VoiceData FriizProcessor::getEditBuffer() const { const Lock l (lock); return edit; }

void FriizProcessor::editVoice (const std::function<void (friiz::VoiceData&)>& change)
{
    const Lock l (lock);
    change (edit);
    edited = true;
    comparing = false;
    changed();
}

bool FriizProcessor::isEdited() const { const Lock l (lock); return edited; }
bool FriizProcessor::isComparing() const { const Lock l (lock); return comparing; }
void FriizProcessor::setComparing (bool c) { const Lock l (lock); comparing = c && edited; changed(); }
uint8_t FriizProcessor::getOperatorMask() const { const Lock l (lock); return opMask; }
void FriizProcessor::setOperatorMask (uint8_t m) { const Lock l (lock); opMask = (uint8_t) (m & 0x3f); changed(); }

bool FriizProcessor::editRecall()
{
    const Lock l (lock);
    if (! hasRecall) return false;
    std::swap (edit, recall);
    edited = true;
    comparing = false;
    changed();
    return true;
}

void FriizProcessor::initVoice()
{
    const Lock l (lock);
    if (edited) { recall = edit; hasRecall = true; }
    friiz::VoiceData v;   // the classic init voice: algorithm 1, only OP1 sounding
    v.op[0].outputLevel = 99;
    v.name = "INIT VOICE";
    edit = v;
    edited = true;
    comparing = false;
    opMask = 0x3f;
    changed();
}

bool FriizProcessor::isInternalProtected() const { const Lock l (lock); return internalProtected; }
void FriizProcessor::setInternalProtected (bool on) { const Lock l (lock); internalProtected = on; }

bool FriizProcessor::storeTo (int index)
{
    {
        const Lock l (lock);
        if (internalProtected || ! juce::isPositiveAndBelow (index, 32)) return false;
        internal[(size_t) index] = edit;
        memory = Memory::internal;
        edited = comparing = false;
        currentVoice = index;
        changed();
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
    return true;
}

void FriizProcessor::loadCartridgeIntoInternal()
{
    {
        const Lock l (lock);
        if (cartridge == noCartridge) return;
        internal = cartridgeBank;
        memory = Memory::internal;
        selectVoiceLocked (currentVoice.load());
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

std::vector<uint8_t> FriizProcessor::internalBankMessage() const
{
    const Lock l (lock);
    return friiz::sysex::makeBankMessage (internal);
}

friiz::Performance FriizProcessor::getPerformance() const { const Lock l (lock); return performance; }
void FriizProcessor::setPerformance (const friiz::Performance& p) { const Lock l (lock); performance = p; changed(); }

// ---------------------------------------------------------------------------- state
void FriizProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    {
        const Lock l (lock);
        copy.setProperty ("voice", currentVoice.load(), nullptr);
        copy.setProperty ("memory", memory == Memory::cartridge ? "cartridge" : "internal", nullptr);
        copy.setProperty ("cartridge", cartridge, nullptr);
        copy.setProperty ("cartridgeName", cartridgeName, nullptr);
        copy.setProperty ("cartridgeData", cartridge == fileCartridge ? toBase64 (cartridgeFile) : juce::String(), nullptr);
        copy.setProperty ("internal", toBase64 (friiz::sysex::packBank (internal)), nullptr);
        std::vector<uint8_t> e (friiz::sysex::packedVoiceSize);
        friiz::sysex::packVoice (edit, e.data());
        copy.setProperty ("edit", toBase64 (e), nullptr);
        copy.setProperty ("edited", edited, nullptr);
        copy.setProperty ("opMask", (int) opMask, nullptr);
        copy.setProperty ("protect", internalProtected, nullptr);
        writePerformance (copy, performance);
    }
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void FriizProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    {
        const Lock l (lock);
        // Internal memory (projects from 0.1 have none: they get the factory voices).
        internal = factoryInternal();
        const auto bytes = fromBase64 (tree.getProperty ("internal").toString());
        std::string err;
        if (bytes.size() == friiz::sysex::bankDataSize)
            friiz::sysex::readBank (bytes.data(), bytes.size(), internal, err);

        // Cartridge.
        cartridge = noCartridge;
        cartridgeName.clear();
        cartridgeFile.clear();
        const int cart = (int) tree.getProperty ("cartridge", noCartridge);
        if (juce::isPositiveAndBelow (cart, friiz::numRomCartridges))
        {
            const auto& rom = friiz::romCartridges()[(size_t) cart];
            cartridge = cart;
            cartridgeName = rom.title;
            cartridgeBank = rom.voices;
        }
        else if (cart == fileCartridge)
        {
            const auto file = fromBase64 (tree.getProperty ("cartridgeData").toString());
            if (friiz::sysex::readBank (file.data(), file.size(), cartridgeBank, err))
            {
                cartridge = fileCartridge;
                cartridgeName = tree.getProperty ("cartridgeName").toString();
                cartridgeFile = file;
            }
        }
        memory = tree.getProperty ("memory").toString() == "cartridge" && cartridge != noCartridge ? Memory::cartridge : Memory::internal;

        // Voice and edit buffer.
        const int voice = juce::jlimit (0, 31, (int) tree.getProperty ("voice", 0));
        currentVoice = voice;
        edit = bankLocked()[(size_t) voice];
        edited = (bool) tree.getProperty ("edited", false);
        const auto e = fromBase64 (tree.getProperty ("edit").toString());
        if (edited && e.size() == friiz::sysex::packedVoiceSize)
            edit = friiz::sysex::unpackVoice (e.data());
        else
            edited = false;
        comparing = hasRecall = false;
        opMask = (uint8_t) ((int) tree.getProperty ("opMask", 0x3f) & 0x3f);
        internalProtected = (bool) tree.getProperty ("protect", false);
        performance = readPerformance (tree);
        changed();
    }
    // Keep only the parameters in the parameter tree.
    for (const auto* id : { "voice", "memory", "cartridge", "cartridgeName", "cartridgeData", "internal", "edit", "edited", "opMask", "protect" })
        tree.removeProperty (id, nullptr);
    state.replaceState (tree);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FriizProcessor();
}
