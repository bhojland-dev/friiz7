#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <atomic>
#include <algorithm>
#include <vector>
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

    // The classic level scale: 0..99 -> 0..127 steps of 0.75 dB.
    inline int levelUnits (int level)
    {
        static const int low[20] = { 0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46 };
        level = juce::jlimit (0, 99, level);
        return level < 20 ? low[level] : 28 + level;
    }

    // Operator gain from its total level (envelope + output level, 0..254, 0.75 dB steps).
    // Full level gives 2.0: a full-level modulator swings the phase by +-2 cycles (+-4 pi),
    // like the original hardware.
    inline float unitsToGain (double units)
    {
        return units <= 100.0 ? 0.0f : (float) std::exp2 ((units - 254.0) * 0.125 + 1.0);
    }

    // Keyboard level scaling in level units (measured hardware behaviour; the tables are from
    // the Apache-2.0 "music synthesizer for Android" project, see NOTICE.md).
    inline int scaleCurve (int group, int depth, int curve)
    {
        static const int expScale[33] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 27, 33, 39, 47,
                                          56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250 };
        int scale;
        if (curve == 0 || curve == 3) scale = (group * depth * 329) >> 12;
        else scale = (expScale[std::min (group, 32)] * depth * 329) >> 15;
        return curve < 2 ? -scale : scale;
    }
    inline int scaleLevel (int note, const OperatorData& o)
    {
        const int offset = note - o.breakPoint - 17;
        if (offset >= 0) return scaleCurve ((offset + 1) / 3, o.rightDepth, o.rightCurve);
        return scaleCurve (-(offset - 1) / 3, o.leftDepth, o.leftCurve);
    }

    // Velocity sensitivity 0..7, in level units (velocity 100 is about neutral).
    inline double velocityUnits (int velocity, int sens)
    {
        static const int table[64] = { 0, 70, 86, 97, 106, 114, 121, 126, 132, 138, 142, 148, 152, 156, 160, 163,
                                       166, 170, 173, 174, 178, 181, 184, 186, 189, 190, 194, 196, 198, 200, 202, 205,
                                       206, 209, 211, 214, 216, 218, 220, 222, 224, 225, 227, 229, 230, 232, 233, 235,
                                       237, 238, 240, 241, 242, 243, 244, 246, 246, 248, 249, 250, 251, 252, 253, 254 };
        const int v = table[juce::jlimit (0, 127, velocity) >> 1] - 239;
        return (double) ((((sens * v + 7) >> 3) << 4)) / 32.0;
    }

    // Envelope rate 0..63 (after rate scaling) -> level units per second.
    inline double rateUnitsPerSecond (int q)
    {
        return 0.0841 * (4 + (q & 3)) * (double) (1 << (q >> 2));
    }
}

class Lfo
{
public:
    void prepare (double sr) { sampleRate = sr; }
    void setSpeed (int speed)
    {
        speed = juce::jlimit (0, 99, speed);
        int sr = speed == 0 ? 1 : (165 * speed) >> 6;
        sr *= sr < 160 ? 11 : 11 + ((sr - 160) >> 4);
        hz = 0.005865 * sr;   // about 0.06 Hz (0) .. 5.8 Hz (35) .. 24 Hz (99)
    }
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

// Four-rate/four-level envelope. It works on the operator's total level (envelope level
// + output level, in 0.75 dB units, 254 = full), like the original: decays fall at a constant
// number of dB per second, attacks jump in at -50 dB and then rise fastest from low levels.
class Envelope
{
public:
    void start (const std::array<uint8_t, 4>& r, const std::array<uint8_t, 4>& l, double outLevel, int rateBoost, double sr)
    {
        for (int i = 0; i < 4; ++i)
        {
            targets[(size_t) i] = (detail::levelUnits (l[(size_t) i]) & ~1) + outLevel;
            const int q = std::min (63, (r[(size_t) i] * 41) / 64 + rateBoost);
            steps[(size_t) i] = detail::rateUnitsPerSecond (q) / sr;
        }
        if (stage < 0) units = 120.0;
        stage = 0;
    }
    void release() { if (stage >= 0 && stage < 3) stage = 3; }
    bool isActive() const { return stage >= 0; }
    void stop() { stage = -1; units = 120.0; }

    double next()
    {
        if (stage < 0) return units;
        const double target = targets[(size_t) stage];
        const double step = steps[(size_t) stage];
        bool reached;
        if (target > units)
        {
            if (units < 186.6) units = 186.6;
            units += step * (17.0 - (units - 133.0) * 0.125);
            reached = units >= target;
        }
        else
        {
            units -= step;
            reached = units <= target;
        }
        if (reached)
        {
            units = target;
            if (stage == 0 || stage == 1) ++stage;
            else if (stage == 3 && l4IsSilent()) stage = -1;
            // stage 2 holds (sustain) until release; stage 3 holds at L4
        }
        return units;
    }
    double units = 120.0;

private:
    bool l4IsSilent() const { return targets[3] < 190.0; }   // below about -48 dB
    std::array<double, 4> targets {}, steps {};
    int stage = -1;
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
    float foot = 0.0f;           // 0..1 (MIDI CC 4)
    float breath = 0.0f;         // 0..1 (MIDI CC 2)
    int bendRange = 2;           // semitones
    int bendStep = 0;            // 0 = smooth, else semitone steps
    double tuneOctaves = 0.0;    // master tune
    float egBias = 0.0f;         // 0..1, lowers operators with amp mod sensitivity
};

// The FUNCTION settings: how the instrument as a whole plays, as on the original.
struct Performance
{
    int masterTune = 64;          // 0..127, 64 = A 440 Hz; the ends are about +-75 cents
    bool mono = false;
    int bendRange = 2;            // 0..12 semitones
    int bendStep = 0;             // 0..12, 0 = smooth
    bool portaFingered = false;   // MONO: FINGERED (glide only when legato) / FULL TIME. POLY: RETAIN / FOLLOW
    bool glissando = false;       // portamento in semitone steps
    int portaTime = 0;            // 0..99, 0 = no portamento

    // A controller (mod wheel, foot, breath, aftertouch): range 0..99 and what it controls.
    struct Source { int range = 0; bool pitch = false, amp = false, egBias = false; };
    Source modWheel { 99, true, false, false };
    Source foot { 0, false, false, false };
    Source breath { 0, false, false, false };
    Source aftertouch { 50, true, false, false };
};

class Voice
{
public:
    void prepare (double sr) { sampleRate = sr; invSampleRate = 1.0 / sr; }

    // startSemis: the pitch the note glides from (portamento), or the note's own pitch.
    // glidePerSecond: semitones per second, 0 = no glide. glissando: glide in semitone steps.
    void noteOn (int note, float velocity, const VoiceData& v, bool keepPhase,
                 double startSemis = -1.0, double glidePerSecond = 0.0, bool gliss = false)
    {
        midiNote = note;
        const int vel = juce::jlimit (1, 127, (int) std::lround (velocity * 127.0f));
        const int pitchNote = note + (v.transpose - 24);
        // Detune is wider on low notes, as on the original.
        const double noteOct = std::log2 (440.0 * std::exp2 ((pitchNote - 69) / 12.0));
        const double detuneStep = 0.0209 * std::exp (-0.396 * noteOct) / 7.0 * noteOct;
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
            s.detuneMul = std::exp2 (detuneStep * (o.detune - 7));

            // Level: output level + keyboard scaling, then velocity.
            const int scaledLevel = juce::jlimit (0, 127, detail::levelUnits (o.outputLevel) + detail::scaleLevel (note, o));
            const double outLevel = std::max (0.0, scaledLevel + detail::velocityUnits (vel, o.velocitySens));

            const int rateBoost = (o.rateScaling * juce::jlimit (0, 31, note / 3 - 7)) >> 3;
            s.env.start (o.rate, o.level, outLevel, rateBoost, sampleRate);
            s.ams = o.ampModSens;
            if (! keepPhase && v.oscKeySync) s.phase = 0.0;
        }
        pitchEnv.start (v, sampleRate);
        setPitch (pitchNote, startSemis, glidePerSecond, gliss);
        fbHistory[0] = fbHistory[1] = 0.0f;
        algorithm = v.algorithm;
        feedbackGain = v.feedback == 0 ? 0.0f : 0.25f * std::ldexp (1.0f, v.feedback - 7);   // FB 7: +-half a cycle
        active = true;
        released = false;
        age = 0;
    }

    // Mono legato: a new key changes the pitch without starting the envelopes again.
    void legatoTo (int note, int transpose, double glidePerSecond, bool gliss)
    {
        midiNote = note;
        released = false;
        setPitch (note + (transpose - 24), currentSemis, glidePerSecond, gliss);
    }
    double pitchSemis() const { return currentSemis; }

    void noteOff() { released = true; for (auto& s : ops) s.env.release(); pitchEnv.release(); }
    void kill() { active = false; for (auto& s : ops) s.env.stop(); }

    // Renders one sample. lfoPitch is in octaves, lfoAmp is 0..1 (depth already applied).
    inline float render (double lfoPitchOctaves, float lfoAmp, const Controls& c)
    {
        const auto& alg = algorithms()[(size_t) algorithm];
        double bendSemis = c.pitchBend * c.bendRange;
        if (c.bendStep > 0) bendSemis = std::round (bendSemis / c.bendStep) * c.bendStep;
        if (glideStep > 0.0)
        {
            const double left = targetSemis - currentSemis;
            if (std::abs (left) <= glideStep) { currentSemis = targetSemis; glideStep = 0.0; }
            else currentSemis += left > 0.0 ? glideStep : -glideStep;
            baseHz = semisToHz (glissando ? std::round (currentSemis) : currentSemis);
        }
        const double pitchMul = std::exp2 (pitchEnv.next() + lfoPitchOctaves + bendSemis / 12.0 + c.tuneOctaves);
        const auto& sine = detail::sine();

        std::array<float, 6> out {};
        float sum = 0.0f;
        bool anyActive = false;
        for (int i = 5; i >= 0; --i)
        {
            auto& s = ops[(size_t) i];
            const double env = s.env.next();
            anyActive = anyActive || (s.env.isActive() && ((alg.carriers >> i) & 1));

            double units = env;
            if (s.ams > 0) units -= (lfoAmp + c.egBias) * ampSensUnits[(size_t) s.ams];
            const float gain = detail::unitsToGain (units);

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
    static double semisToHz (double semis) { return 440.0 * std::exp2 ((semis - 69.0) / 12.0); }

    void setPitch (int pitchNote, double startSemis, double glidePerSecond, bool gliss)
    {
        targetSemis = pitchNote;
        glissando = gliss;
        if (startSemis >= 0.0 && glidePerSecond > 0.0 && std::abs (startSemis - targetSemis) > 1.0e-6)
        {
            currentSemis = startSemis;
            glideStep = glidePerSecond * invSampleRate;
        }
        else
        {
            currentSemis = targetSemis;
            glideStep = 0.0;
        }
        baseHz = semisToHz (glissando ? std::round (currentSemis) : currentSemis);
    }

    struct OpState
    {
        Envelope env;
        double phase = 0.0, ratio = 1.0, fixedHz = 0.0, detuneMul = 1.0;
        int ams = 0;
    };
    std::array<OpState, 6> ops {};
    PitchEnvelope pitchEnv;
    std::array<float, 2> fbHistory {};
    static constexpr std::array<double, 4> ampSensUnits { 0.0, 14.0, 30.0, 56.0 };
    double sampleRate = 44100.0, invSampleRate = 1.0 / 44100.0, baseHz = 440.0;
    double currentSemis = 69.0, targetSemis = 69.0, glideStep = 0.0;
    bool glissando = false;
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
        monoStack.clear();
        monoStack.reserve (128);
        lastSemis = -1.0;
    }

    void setVoice (const VoiceData& v) { voice = v; lfo.setSpeed (v.lfoSpeed); }
    const VoiceData& getVoice() const { return voice; }
    void setPerformance (const Performance& p)
    {
        if (p.mono != perf.mono) allNotesOff();
        perf = p;
    }
    void setMasterVolume (float v) { volume = v; }
    void setUiPitchBend (float b) { uiBend = b; }
    void setUiModWheel (float m) { uiMod = m; }
    Controls controls;

    void allNotesOff() { for (auto& v : voices) v.kill(); heldBySustain.fill (false); monoStack.clear(); }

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
        else if (m.isControllerOfType (2)) controls.breath = m.getControllerValue() / 127.0f;
        else if (m.isControllerOfType (4)) controls.foot = m.getControllerValue() / 127.0f;
        else if (m.isSustainPedalOn()) sustain = true;
        else if (m.isSustainPedalOff()) { sustain = false; releaseSustained(); }
        else if (m.isChannelPressure()) controls.aftertouch = m.getChannelPressureValue() / 127.0f;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
    }

private:
    // Portamento speed in semitones per second (0 = off): about 0.02 s per octave at 20,
    // 0.13 s at 50 and 3 s at 99.
    double glideRate() const
    {
        if (perf.portaTime <= 0) return 0.0;
        return 12.0 / (0.005 * std::exp (0.065 * perf.portaTime));
    }

    void noteOn (int note, float velocity)
    {
        const double pitch = note + (voice.transpose - 24);
        const double rate = glideRate();
        if (perf.mono) { monoNoteOn (note, velocity, rate); lastSemis = pitch; return; }

        const double start = (rate > 0.0 && lastSemis >= 0.0) ? lastSemis : -1.0;
        lastSemis = pitch;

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
        target->noteOn (note, velocity, voice, keep, start, rate, perf.glissando);
        heldBySustain[(size_t) note] = false;
        if (voice.lfoKeySync) { lfo.reset(); lfoDelayCount = 0; }
    }

    // MONO: one voice, the last key pressed wins; playing legato does not start the
    // envelopes again, and releasing a key returns to the key still held before it.
    void monoNoteOn (int note, float velocity, double rate)
    {
        auto& v = voices[0];
        const bool legato = v.active && ! v.released && ! monoStack.empty();
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);
        heldBySustain[(size_t) note] = false;
        const bool glide = rate > 0.0 && (legato || ! perf.portaFingered);
        if (legato)
        {
            v.legatoTo (note, voice.transpose, glide ? rate : 0.0, perf.glissando);
            return;
        }
        const double start = glide && lastSemis >= 0.0 ? (v.active ? v.pitchSemis() : lastSemis) : -1.0;
        v.noteOn (note, velocity, voice, v.active, start, glide ? rate : 0.0, perf.glissando);
        if (voice.lfoKeySync) { lfo.reset(); lfoDelayCount = 0; }
    }

    void monoNoteOff (int note)
    {
        const bool wasTop = ! monoStack.empty() && monoStack.back() == note;
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        auto& v = voices[0];
        if (! wasTop || ! v.active) return;
        if (! monoStack.empty())
        {
            const bool glide = glideRate() > 0.0;
            v.legatoTo (monoStack.back(), voice.transpose, glide ? glideRate() : 0.0, perf.glissando);
            lastSemis = monoStack.back() + (voice.transpose - 24);
        }
        else if (sustain) heldBySustain[(size_t) note] = true;
        else v.noteOff();
    }

    void noteOff (int note)
    {
        if (perf.mono) { monoNoteOff (note); return; }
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
        controls.bendRange = perf.bendRange;
        controls.bendStep = perf.bendStep;
        controls.tuneOctaves = (perf.masterTune - 64) / 64.0 * 75.0 / 1200.0;

        // Controllers, each with its own range and assignment (FUNCTION 17..24).
        double pitchExtra = 0.0, ampExtra = 0.0, bias = 0.0;
        auto add = [&] (const Performance::Source& src, float value)
        {
            const double x = value * src.range / 99.0;
            if (src.pitch) pitchExtra += x;
            if (src.amp) ampExtra += x;
            if (src.egBias) bias += x;
        };
        add (perf.modWheel, controls.modWheel);
        add (perf.foot, controls.foot);
        add (perf.breath, controls.breath);
        add (perf.aftertouch, controls.aftertouch);
        controls.egBias = (float) std::min (1.0, bias);

        static const double pmsOctaves[8] = { 0.0, 10 / 255.0, 20 / 255.0, 33 / 255.0, 55 / 255.0, 92 / 255.0, 153 / 255.0, 1.0 };
        const double pms = pmsOctaves[voice.pitchModSens & 7];
        // LFO delay: a wait, then a fade-in (both from the original's timing).
        const int a = 99 - voice.lfoDelay;
        const int av = (16 + (a & 15)) << (1 + (a >> 4));
        const double delaySamples = voice.lfoDelay == 0 ? 0.0 : 170.5 / av * sampleRate;
        const double fadeSamples = 170.5 / std::max (128, av & 0xff80) * sampleRate;

        for (int i = start; i < end; ++i)
        {
            const float l = lfo.tick (voice.lfoWave, rng);
            double fade = 1.0;
            if (delaySamples > 0.0)
            {
                fade = juce::jlimit (0.0, 1.0, (lfoDelayCount - delaySamples) / fadeSamples);
                ++lfoDelayCount;
            }
            // Controllers add vibrato and tremolo on top of the voice's PMD and AMD.
            const double pitchDepth = std::min (1.0, voice.lfoPitchDepth / 99.0 * fade + pitchExtra);
            const double lfoPitch = l * pitchDepth * pms;
            const double ampDepth = std::min (1.0, voice.lfoAmpDepth / 99.0 * fade + ampExtra);
            const float lfoAmp = (float) ((1.0 - l) * 0.5 * ampDepth);

            float s = 0.0f;
            for (auto& v : voices) if (v.active) s += v.render (lfoPitch, lfoAmp, controls);

            // Gentle DC blocker, gain, and a soft limit so 16 loud notes never clip.
            const float y = s - dcX + 0.9995f * dcY;
            dcX = s; dcY = y;
            float outS = y * 0.2f * volume;
            outS = std::tanh (outS);   // soft limit: never above full scale
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addSample (ch, i, outS);
        }
    }

    std::array<Voice, numVoices> voices {};
    VoiceData voice;
    Performance perf;
    std::vector<int> monoStack;
    double lastSemis = -1.0;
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
