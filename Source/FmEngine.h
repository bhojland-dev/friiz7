#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <atomic>
#include "VoiceData.h"

// The Friiz7 sound engine: six-operator phase-modulation FM in the classic 1983 style.
// 16 notes of polyphony, 32 algorithms, operator feedback, four-rate/four-level envelopes,
// keyboard level and rate scaling, velocity sensitivity, a pitch envelope and one LFO.
namespace friiz
{
namespace detail
{
    constexpr double twoPi = 6.283185307179586;

    // Sine table with linear interpolation; phase in cycles.
    struct SineTable
    {
        static constexpr int size = 4096;
        std::array<float, size + 1> t {};
        SineTable() { for (int i = 0; i <= size; ++i) t[(size_t) i] = (float) std::sin (twoPi * i / size); }
        inline float operator() (double cycles) const noexcept
        {
            double x = (cycles - std::floor (cycles)) * size;
            const int i = (int) x;
            const float f = (float) (x - i);
            return t[(size_t) i] + f * (t[(size_t) i + 1] - t[(size_t) i]);
        }
    };
    inline const SineTable& sine() { static const SineTable s; return s; }

    // An envelope or output level 0..99 on the classic scale, in steps of about 0.75 dB.
    inline double levelUnits (int level)
    {
        static const int low[20] = { 0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46 };
        level = juce::jlimit (0, 99, level);
        return level < 20 ? low[level] : 28 + level;    // 0..127
    }
    inline double unitsToGain (double units)       // 127 = full level
    {
        if (units <= 0.0) return 0.0;
        return std::exp2 ((units - 127.0) * 0.12458);   // 0.75 dB per unit
    }

    // Keyboard level scaling, in level units.
    inline double scaleCurve (int group, int depth, int curve)
    {
        if (group <= 0 || depth == 0) return 0.0;
        double amount;
        if (curve == 0 || curve == 3) amount = group * depth / 32.0 * 1.4;          // linear
        else amount = depth / 99.0 * (std::pow (2.0, std::min (group, 30) / 4.0) - 1.0) * 1.7;  // exponential
        return (curve == 0 || curve == 1) ? -amount : amount;
    }
}

class Lfo
{
public:
    void prepare (double sr) { sampleRate = sr; }
    void setSpeed (int speed) { hz = 0.062 * std::pow (1.0696, juce::jlimit (0, 99, speed)); }
    void reset() { phase = 0.0; sh = 0.0f; }
    // Returns -1..1 (amplitude modulation uses (1 - value) / 2 so it only ever reduces level).
    float tick (int wave, juce::Random& rng)
    {
        phase += hz / sampleRate;
        if (phase >= 1.0) { phase -= 1.0; sh = rng.nextFloat() * 2.0f - 1.0f; }
        switch (wave)
        {
            case 0:  return (float) (phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase);
            case 1:  return (float) (1.0 - 2.0 * phase);
            case 2:  return (float) (2.0 * phase - 1.0);
            case 3:  return phase < 0.5 ? 1.0f : -1.0f;
            case 4:  return detail::sine() (phase);
            default: return sh;
        }
    }
    double hz = 1.0, phase = 0.0, sampleRate = 44100.0;
    float sh = 0.0f;
};

// Four-rate/four-level envelope working in level units (about 0.75 dB each).
class Envelope
{
public:
    void start (const std::array<uint8_t, 4>& r, const std::array<uint8_t, 4>& l, int rateBoost, double sr)
    {
        sampleRate = sr;
        for (int i = 0; i < 4; ++i)
        {
            targets[(size_t) i] = detail::levelUnits (l[(size_t) i]);
            const int q = juce::jlimit (0, 63, (r[(size_t) i] * 41) / 64 + rateBoost);
            speeds[(size_t) i] = 2.4 * std::pow (2.0, q / 4.0) / 0.75;   // level units per second
        }
        if (stage < 0 || units < targets[3]) units = std::max (units, targets[3]);
        stage = 0;
        if (targets[0] > units && units < 40.0) units = 40.0;   // attacks start with a jump
    }
    void release() { if (stage >= 0 && stage < 3) stage = 3; }
    bool isActive() const { return stage >= 0; }
    bool isReleasing() const { return stage == 3; }
    void stop() { stage = -1; units = 0.0; }

    double next()
    {
        if (stage < 0) return 0.0;
        const double target = targets[(size_t) stage];
        double step = speeds[(size_t) stage] / sampleRate;
        bool reached;
        if (target > units)
        {
            step *= 1.0 + (target - units) / 12.0;   // attacks curve upward
            reached = units + step >= target;
            units = reached ? target : units + step;
        }
        else
        {
            reached = units - step <= target;
            units = reached ? target : units - step;
        }

        if (reached)
        {
            if (stage == 0 || stage == 1) ++stage;
            else if (stage == 3 && target <= 0.0) stage = -1;
            // stage 2 holds (sustain) until release; stage 3 holds at L4
        }
        return units;
    }
    double units = 0.0;

private:
    std::array<double, 4> targets {}, speeds {};
    int stage = -1;
    double sampleRate = 44100.0;
};

class PitchEnvelope
{
public:
    static double toOctaves (int level)   // 50 = none, 0 = about -4 octaves, 99 = about +4
    {
        const double x = (juce::jlimit (0, 99, level) - 50) / 49.5;
        return 4.0 * x * std::abs (x) * 0.85 + x * 0.6;
    }
    void start (const VoiceData& v, double sr)
    {
        sampleRate = sr;
        for (int i = 0; i < 4; ++i)
        {
            levels[(size_t) i] = toOctaves (v.pitchLevel[(size_t) i]);
            rates[(size_t) i] = 0.012 * std::pow (1.095, v.pitchRate[(size_t) i]);   // octaves per second
        }
        value = levels[3];
        stage = 0;
    }
    void release() { stage = 3; }
    double next()
    {
        if (stage < 0) return value;
        const double target = levels[(size_t) stage];
        const double step = rates[(size_t) stage] / sampleRate;
        const bool reached = std::abs (target - value) <= step;
        value = reached ? target : value + (value < target ? step : -step);
        if (reached && (stage == 0 || stage == 1)) ++stage;
        return value;
    }

private:
    std::array<double, 4> levels {}, rates {};
    double value = 0.0, sampleRate = 44100.0;
    int stage = -1;
};

struct Controls
{
    float pitchBend = 0.0f;      // -1..1
    float modWheel = 0.0f;       // 0..1
    float aftertouch = 0.0f;     // 0..1
    int bendRange = 2;           // semitones
};

class Voice
{
public:
    void prepare (double sr) { sampleRate = sr; invSampleRate = 1.0 / sr; }

    void noteOn (int note, float velocity, const VoiceData& v, bool keepPhase)
    {
        midiNote = note;
        const int vel = juce::jlimit (1, 127, (int) std::lround (velocity * 127.0f));
        const int pitchNote = note + (v.transpose - 24);
        for (int i = 0; i < 6; ++i)
        {
            const auto& o = v.op[(size_t) i];
            auto& s = ops[(size_t) i];

            // Frequency.
            if (o.fixedFrequency)
            {
                s.fixedHz = std::pow (10.0, o.coarse & 3) * std::pow (10.0, o.fine / 100.0);
                s.ratio = 0.0;
            }
            else
            {
                s.ratio = (o.coarse == 0 ? 0.5 : (double) o.coarse) * (1.0 + o.fine / 100.0);
                s.fixedHz = 0.0;
            }
            s.detuneMul = std::exp2 ((o.detune - 7) * 0.9 / 1200.0);

            // Level: output level + keyboard scaling + velocity.
            double units = detail::levelUnits (o.outputLevel);
            const int bp = o.breakPoint + 21;
            if (note < bp) units += detail::scaleCurve ((bp - note + 2) / 3, o.leftDepth, o.leftCurve);
            else           units += detail::scaleCurve ((note - bp + 2) / 3, o.rightDepth, o.rightCurve);
            const double velDb = o.velocitySens * 5.2 * std::pow (1.0 - vel / 127.0, 0.8);
            units -= velDb / 0.75;
            s.levelUnits = juce::jlimit (0.0, 127.0, units);

            const int rateBoost = (o.rateScaling * std::max (0, pitchNote / 3 - 7)) / 8;
            s.env.start (o.rate, o.level, rateBoost, sampleRate);
            s.ams = o.ampModSens;
            if (! keepPhase && v.oscKeySync) s.phase = 0.0;
        }
        pitchEnv.start (v, sampleRate);
        baseHz = 440.0 * std::pow (2.0, (pitchNote - 69) / 12.0);
        fbHistory[0] = fbHistory[1] = 0.0f;
        algorithm = v.algorithm;
        feedbackGain = v.feedback == 0 ? 0.0f : 0.25f * std::ldexp (1.0f, v.feedback - 7);   // FB 7: +-half a cycle
        active = true;
        released = false;
        age = 0;
    }

    void noteOff() { released = true; for (auto& s : ops) s.env.release(); pitchEnv.release(); }
    void kill() { active = false; for (auto& s : ops) s.env.stop(); }

    // Renders one sample. lfoPitch is in octaves, lfoAmp is 0..1 (depth already applied).
    inline float render (double lfoPitchOctaves, float lfoAmp, const Controls& c)
    {
        const auto& alg = algorithms()[(size_t) algorithm];
        const double bend = c.pitchBend * c.bendRange / 12.0;
        const double pitchMul = std::exp2 (pitchEnv.next() + lfoPitchOctaves + bend);
        const auto& sine = detail::sine();

        std::array<float, 6> out {};
        float sum = 0.0f;
        bool anyActive = false;
        for (int i = 5; i >= 0; --i)
        {
            auto& s = ops[(size_t) i];
            const double env = s.env.next();
            anyActive = anyActive || (s.env.isActive() && ((alg.carriers >> i) & 1));

            double units = env + s.levelUnits - 127.0;
            if (s.ams > 0) units -= lfoAmp * ampSensUnits[(size_t) s.ams];
            const float gain = (float) detail::unitsToGain (units);

            double mod = 0.0;
            const uint8_t mods = alg.modulators[(size_t) i];
            for (int m = i + 1; m < 6; ++m)
                if ((mods >> m) & 1) mod += out[(size_t) m];
            if (i == alg.feedbackTo && feedbackGain > 0.0f)
                mod += (fbHistory[0] + fbHistory[1]) * feedbackGain;

            const double hz = s.ratio > 0.0 ? baseHz * s.ratio * pitchMul : s.fixedHz;
            s.phase += hz * s.detuneMul * invSampleRate;
            if (s.phase > 1.0e6) s.phase -= std::floor (s.phase);
            out[(size_t) i] = sine (s.phase + mod) * gain;

            if (i == alg.feedbackFrom)
            {
                fbHistory[1] = fbHistory[0];
                fbHistory[0] = out[(size_t) i];
            }
            if ((alg.carriers >> i) & 1) sum += out[(size_t) i];
        }
        ++age;
        if (! anyActive) active = false;
        return sum;
    }

    bool active = false, released = false;
    int midiNote = -1;
    int64_t age = 0;

private:
    struct OpState
    {
        Envelope env;
        double phase = 0.0, ratio = 1.0, fixedHz = 0.0, detuneMul = 1.0, levelUnits = 0.0;
        int ams = 0;
    };
    std::array<OpState, 6> ops {};
    PitchEnvelope pitchEnv;
    std::array<float, 2> fbHistory {};
    static constexpr std::array<double, 4> ampSensUnits { 0.0, 14.0, 30.0, 56.0 };
    double sampleRate = 44100.0, invSampleRate = 1.0 / 44100.0, baseHz = 440.0;
    int algorithm = 0;
    float feedbackGain = 0.0f;
};

class Engine
{
public:
    static constexpr int numVoices = 16;

    void prepare (double sr)
    {
        sampleRate = sr;
        for (auto& v : voices) { v.prepare (sr); v.kill(); }
        lfo.prepare (sr);
        lfo.reset();
        sustain = false;
        heldBySustain.fill (false);
        dcX = dcY = 0.0f;
    }

    void setVoice (const VoiceData& v) { voice = v; lfo.setSpeed (v.lfoSpeed); }
    const VoiceData& getVoice() const { return voice; }
    void setMasterVolume (float v) { volume = v; }
    void setUiPitchBend (float b) { uiBend = b; }
    void setUiModWheel (float m) { uiMod = m; }
    Controls controls;

    void allNotesOff() { for (auto& v : voices) v.kill(); heldBySustain.fill (false); }

    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
    {
        const int n = buffer.getNumSamples();
        int pos = 0;
        for (const auto meta : midi)
        {
            const int at = juce::jlimit (0, n, meta.samplePosition);
            renderRange (buffer, pos, at);
            pos = at;
            handle (meta.getMessage());
        }
        renderRange (buffer, pos, n);
    }

    void handle (const juce::MidiMessage& m)
    {
        if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) midiBend = (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isControllerOfType (1)) midiMod = m.getControllerValue() / 127.0f;
        else if (m.isSustainPedalOn()) sustain = true;
        else if (m.isSustainPedalOff()) { sustain = false; releaseSustained(); }
        else if (m.isChannelPressure()) controls.aftertouch = m.getChannelPressureValue() / 127.0f;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
    }

private:
    void noteOn (int note, float velocity)
    {
        // Same key again: reuse its voice. Otherwise a free voice, else the oldest one.
        Voice* target = nullptr;
        for (auto& v : voices) if (v.active && v.midiNote == note) { target = &v; break; }
        if (! target) for (auto& v : voices) if (! v.active) { target = &v; break; }
        if (! target)
        {
            for (auto& v : voices)
                if (v.released && (! target || v.age > target->age)) target = &v;
            if (! target)
                for (auto& v : voices) if (! target || v.age > target->age) target = &v;
        }
        const bool keep = target->active;
        target->noteOn (note, velocity, voice, keep);
        heldBySustain[(size_t) note] = false;
        if (voice.lfoKeySync) { lfo.reset(); lfoDelayCount = 0; }
    }

    void noteOff (int note)
    {
        if (sustain) { heldBySustain[(size_t) note] = true; return; }
        for (auto& v : voices) if (v.active && v.midiNote == note && ! v.released) v.noteOff();
    }

    void releaseSustained()
    {
        for (int k = 0; k < 128; ++k)
            if (heldBySustain[(size_t) k])
            {
                heldBySustain[(size_t) k] = false;
                for (auto& v : voices) if (v.active && v.midiNote == k && ! v.released) v.noteOff();
            }
    }

    void renderRange (juce::AudioBuffer<float>& buffer, int start, int end)
    {
        if (end <= start) return;
        controls.pitchBend = juce::jlimit (-1.0f, 1.0f, midiBend + uiBend);
        controls.modWheel = juce::jlimit (0.0f, 1.0f, std::max (midiMod, uiMod));

        static const double pmsOctaves[8] = { 0.0, 0.04, 0.08, 0.13, 0.2, 0.33, 0.5, 1.0 };
        const double pms = pmsOctaves[voice.pitchModSens & 7];
        const double delaySamples = voice.lfoDelay == 0 ? 0.0 : 0.05 * std::pow (1.06, voice.lfoDelay) * sampleRate;

        for (int i = start; i < end; ++i)
        {
            const float l = lfo.tick (voice.lfoWave, rng);
            double fade = 1.0;
            if (delaySamples > 0.0)
            {
                fade = juce::jlimit (0.0, 1.0, (lfoDelayCount - delaySamples) / (0.5 * delaySamples + 1.0));
                ++lfoDelayCount;
            }
            // The mod wheel adds pitch vibrato on top of the voice's PMD (classic default assign).
            const double pitchDepth = std::min (1.0, voice.lfoPitchDepth / 99.0 * fade + controls.modWheel + controls.aftertouch * 0.5);
            const double lfoPitch = l * pitchDepth * pms;
            const float lfoAmp = (float) ((1.0 - l) * 0.5 * (voice.lfoAmpDepth / 99.0) * fade);

            float s = 0.0f;
            for (auto& v : voices) if (v.active) s += v.render (lfoPitch, lfoAmp, controls);

            // Gentle DC blocker, gain, and a soft limit so 16 loud notes never clip.
            const float y = s - dcX + 0.9995f * dcY;
            dcX = s; dcY = y;
            float outS = y * 0.42f * volume;
            outS = std::tanh (outS);   // soft limit: never above full scale
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addSample (ch, i, outS);
        }
    }

    std::array<Voice, numVoices> voices {};
    VoiceData voice;
    Lfo lfo;
    juce::Random rng { 7 };
    double sampleRate = 44100.0;
    int64_t lfoDelayCount = 0;
    float volume = 0.8f, uiBend = 0.0f, uiMod = 0.0f, midiBend = 0.0f, midiMod = 0.0f;
    float dcX = 0.0f, dcY = 0.0f;
    bool sustain = false;
    std::array<bool, 128> heldBySustain {};
};
} // namespace friiz
