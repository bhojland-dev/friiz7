// Offline test of the Friiz7 sound engine: plays every internal and cartridge voice, checks
// that it sounds, does not clip and stops after release, checks the .syx bank format, mono and
// portamento, and writes a demo WAV of the 32 internal voices (and one of the 128 cartridge voices).
#include <juce_audio_formats/juce_audio_formats.h>
#include "FmEngine.h"
#include "Presets.h"
#include "Cartridges.h"
#include "Sysex.h"

namespace
{
    int failures = 0;
    void check (bool ok, const juce::String& what)
    {
        if (! ok) { ++failures; std::cout << "FAIL: " << what << "\n"; }
    }

    struct Stats { float peak = 0, rms = 0; };
    Stats stats (const juce::AudioBuffer<float>& b, int start, int len)
    {
        Stats s; double sum = 0;
        for (int i = start; i < start + len; ++i)
        {
            const float x = b.getSample (0, i);
            s.peak = std::max (s.peak, std::abs (x));
            sum += (double) x * x;
        }
        s.rms = (float) std::sqrt (sum / std::max (1, len));
        return s;
    }
}

namespace
{
    constexpr double sr = 48000.0;
    const int perVoice = (int) (sr * 3.5);   // 1.2 s held, then the release

    juce::AudioBuffer<float> renderNotes (friiz::Engine& engine, const juce::MidiBuffer& midi, int length)
    {
        juce::AudioBuffer<float> out (1, length);
        out.clear();
        // Render in blocks like a host would.
        const int block = 256;
        for (int pos = 0; pos < length; pos += block)
        {
            const int n = std::min (block, length - pos);
            juce::MidiBuffer part;
            for (const auto m : midi)
                if (m.samplePosition >= pos && m.samplePosition < pos + n)
                    part.addEvent (m.getMessage(), m.samplePosition - pos);
            juce::AudioBuffer<float> chunk (out.getArrayOfWritePointers(), 1, pos, n);
            engine.process (chunk, part);
        }
        return out;
    }

    juce::AudioBuffer<float> testVoice (const friiz::VoiceData& v, const juce::String& tag)
    {
        check (v.name.size() <= 10, tag + " name fits the display: " + juce::String (v.name));

        friiz::Engine engine;
        engine.prepare (sr);
        engine.setVoice (v);

        const auto name = juce::String (v.name);
        const bool low = name.contains ("BASS") || name.contains ("TIMPANI") || name.contains ("KICK");
        const int root = low ? 40 : 60;
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, root, (juce::uint8) 100), 0);
        if (! low)
        {
            midi.addEvent (juce::MidiMessage::noteOn (1, root + 4, (juce::uint8) 90), 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, root + 7, (juce::uint8) 90), 0);
        }
        const int holdLen = (int) (sr * 1.2);
        for (int k : { root, root + 4, root + 7 })
            midi.addEvent (juce::MidiMessage::noteOff (1, k), holdLen);

        auto out = renderNotes (engine, midi, perVoice);
        const auto held = stats (out, 0, holdLen);
        const auto tail = stats (out, perVoice - (int) (sr * 0.1), (int) (sr * 0.1));
        std::cout << tag.paddedRight (' ', 7) << " " << name.paddedRight (' ', 11)
                  << " peak " << juce::String (held.peak, 3) << "  rms " << juce::String (held.rms, 3)
                  << "  tail " << juce::String (tail.rms, 5) << "\n";
        check (held.rms > 0.01f, tag + " " + name + " makes sound");
        check (held.peak < 1.0f, tag + " " + name + " stays below full scale");
        check (tail.rms < 0.01f, tag + " " + name + " stops after the keys are released");
        return out;
    }

    void writeWav (const juce::String& fileName, const juce::AudioBuffer<float>& audio)
    {
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (fileName);
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, 1, 16, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
        std::cout << "Wrote " << f.getFullPathName() << "\n";
    }

    void testSysex()
    {
        using namespace friiz::sysex;
        auto sameBytes = [] (const friiz::VoiceData& a, const friiz::VoiceData& b)
        {
            std::array<uint8_t, packedVoiceSize> x {}, y {};
            packVoice (a, x.data());
            packVoice (b, y.data());
            return x == y;
        };
        Bank internal {};
        for (size_t i = 0; i < 32; ++i) internal[i] = friiz::internalVoices()[i];

        std::vector<Bank> banks { internal };
        for (const auto& rom : friiz::romCartridges()) banks.push_back (rom.voices);
        for (const auto& bank : banks)
            for (const auto& v : bank)
            {
                std::array<uint8_t, packedVoiceSize> bytes {};
                packVoice (v, bytes.data());
                const auto back = unpackVoice (bytes.data());
                check (sameBytes (v, back) && back.name == juce::String (v.name).trimEnd().toStdString(),
                       "voice survives the .syx format: " + juce::String (v.name));
            }

        const auto message = makeBankMessage (internal);
        check (message.size() == bankMessageSize && message.front() == 0xf0 && message.back() == 0xf7, "bank message has the right size and frame");
        int sum = 0;
        for (size_t i = 6; i < 6 + bankDataSize; ++i) sum += message[i];
        check (((sum + message[6 + bankDataSize]) & 127) == 0, "bank message checksum is right");

        Bank read {};
        std::string error;
        check (readBank (message.data(), message.size(), read, error), "reads a bank message");
        bool same = true;
        for (size_t i = 0; i < 32; ++i) same = same && sameBytes (read[i], internal[i]);
        check (same, "a bank message reads back the same voices");

        std::vector<uint8_t> withJunk { 0x00, 0x7f, 0xf0, 0x43, 0x10, 0x00, 0xf7 };   // other data before the bank
        withJunk.insert (withJunk.end(), message.begin(), message.end());
        check (readBank (withJunk.data(), withJunk.size(), read, error), "finds a bank after other data");

        const auto raw = packBank (internal);
        check (readBank (raw.data(), raw.size(), read, error), "reads 4096 bytes of bare voice data");

        std::vector<uint8_t> junk (500, 0x41);
        check (! readBank (junk.data(), junk.size(), read, error), "refuses a file that is not a bank");
    }

    void testPerformance()
    {
        const auto& v = friiz::internalVoices()[12];   // SYNTH LEAD
        friiz::Engine engine;
        engine.prepare (sr);
        engine.setVoice (v);
        friiz::Performance perf;
        perf.mono = true;
        perf.portaTime = 60;
        perf.glissando = true;
        perf.bendRange = 12;
        engine.setPerformance (perf);

        // Legato: second key while the first is held, then release the second (back to the first).
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        midi.addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100), (int) (sr * 0.3));
        midi.addEvent (juce::MidiMessage::noteOff (1, 72), (int) (sr * 0.6));
        midi.addEvent (juce::MidiMessage::noteOff (1, 60), (int) (sr * 0.9));
        const auto out = renderNotes (engine, midi, (int) (sr * 2.5));
        const auto held = stats (out, 0, (int) (sr * 0.9));
        const auto tail = stats (out, (int) (sr * 2.4), (int) (sr * 0.1));
        check (held.rms > 0.01f && held.peak < 1.0f, "mono with portamento plays");
        check (tail.rms < 0.01f, "mono note stops after the last key is released");
    }
}

int main (int argc, char* argv[])
{
    const auto& voices = friiz::internalVoices();
    check (voices.size() == 32, "there are 32 internal voices");

    juce::AudioBuffer<float> demo (1, perVoice * (int) voices.size());
    demo.clear();
    for (size_t vi = 0; vi < voices.size(); ++vi)
    {
        const auto out = testVoice (voices[vi], "INT " + juce::String (vi + 1));
        demo.copyFrom (0, perVoice * (int) vi, out, 0, 0, perVoice);
    }

    // The cartridge demo: the first 1.65 s of each of the 128 cartridge voices, faded out, with a
    // short pause between the cartridges.
    const int snippet = (int) (sr * 1.65), fade = (int) (sr * 0.12), pause = (int) (sr * 0.6);
    juce::AudioBuffer<float> cartDemo (1, (int) friiz::romCartridges().size() * (32 * snippet + pause));
    cartDemo.clear();
    int pos = 0;
    for (size_t c = 0; c < friiz::romCartridges().size(); ++c)
    {
        const auto& rom = friiz::romCartridges()[c];
        for (size_t vi = 0; vi < 32; ++vi)
        {
            const auto out = testVoice (rom.voices[vi], "R" + juce::String (c + 1) + "-" + juce::String (vi + 1));
            cartDemo.copyFrom (0, pos, out, 0, 0, snippet);
            cartDemo.applyGainRamp (0, pos + snippet - fade, fade, 1.0f, 0.0f);
            pos += snippet;
        }
        pos += pause;
    }
    testSysex();
    testPerformance();

    if (argc > 1) writeWav (argv[1], demo);
    if (argc > 2) writeWav (argv[2], cartDemo);

    std::cout << (failures == 0 ? "All tests passed\n" : juce::String (failures) + " test(s) failed\n");
    return failures == 0 ? 0 : 1;
}
