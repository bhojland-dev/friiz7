// Offline test of the Friiz7 sound engine: plays every internal voice, checks that it sounds,
// does not clip and stops after release, and writes a demo WAV of all 32 voices.
#include <juce_audio_formats/juce_audio_formats.h>
#include "FmEngine.h"
#include "Presets.h"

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

int main (int argc, char* argv[])
{
    const double sr = 48000.0;
    const auto& voices = friiz::internalVoices();
    check (voices.size() == 32, "there are 32 internal voices");

    juce::AudioBuffer<float> demo (1, 0);
    const int perVoice = (int) (sr * 3.5);   // 1.2 s held, then the release
    demo.setSize (1, perVoice * (int) voices.size());
    demo.clear();

    for (size_t vi = 0; vi < voices.size(); ++vi)
    {
        const auto& v = voices[vi];
        check (v.name.size() <= 10, "voice name fits the display: " + juce::String (v.name));

        friiz::Engine engine;
        engine.prepare (sr);
        engine.setVoice (v);

        const bool low = juce::String (v.name).contains ("BASS") || v.name == "TIMPANI";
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

        juce::AudioBuffer<float> out (1, perVoice);
        out.clear();
        // Render in blocks like a host would.
        const int block = 256;
        for (int pos = 0; pos < perVoice; pos += block)
        {
            const int n = std::min (block, perVoice - pos);
            juce::MidiBuffer part;
            for (const auto m : midi)
                if (m.samplePosition >= pos && m.samplePosition < pos + n)
                    part.addEvent (m.getMessage(), m.samplePosition - pos);
            juce::AudioBuffer<float> chunk (out.getArrayOfWritePointers(), 1, pos, n);
            engine.process (chunk, part);
        }

        const auto held = stats (out, 0, holdLen);
        const auto tail = stats (out, perVoice - (int) (sr * 0.1), (int) (sr * 0.1));
        std::cout << juce::String (vi + 1).paddedLeft (' ', 2) << " " << juce::String (v.name).paddedRight (' ', 11)
                  << " peak " << juce::String (held.peak, 3) << "  rms " << juce::String (held.rms, 3)
                  << "  tail " << juce::String (tail.rms, 5) << "\n";
        check (held.rms > 0.01f, juce::String (v.name) + " makes sound");
        check (held.peak < 1.0f, juce::String (v.name) + " stays below full scale");
        check (tail.rms < 0.01f, juce::String (v.name) + " stops after the keys are released");

        demo.copyFrom (0, perVoice * (int) vi, out, 0, 0, perVoice);
    }

    if (argc > 1)
    {
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, 1, 16, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (demo, 0, demo.getNumSamples());
        std::cout << "Wrote " << f.getFullPathName() << "\n";
    }

    std::cout << (failures == 0 ? "All tests passed\n" : juce::String (failures) + " test(s) failed\n");
    return failures == 0 ? 0 : 1;
}
