#include "Presets.h"
#include <cmath>

// Friiz7's own 32 voices, programmed from scratch in the spirit of the classic 1983 factory
// sounds: electric pianos, brass, basses, bells, mallets, plucks, organs and pads.
// Rates and levels mean what they mean on the original (see FmEngine.h): for example a decay
// rate of 25 falls about 4 dB per second, 40 about 20 dB/s and 60 about 190 dB/s, and a
// full-level modulator (99) bends the phase by +-2 cycles.
// Operators are listed OP1..OP6. Envelopes: R1 R2 R3 R4, L1 L2 L3 L4.
namespace friiz
{
namespace
{
    struct Eg { int r1, r2, r3, r4, l1, l2, l3, l4; };

    OperatorData op (double ratio, int level, Eg e, int vel = 2, int rateScale = 2, int detune = 7,
                     int ams = 0)
    {
        OperatorData o;
        // ratio -> coarse + fine (ratio = coarse * (1 + fine / 100), coarse 0 means 0.5)
        if (ratio < 1.0) { o.coarse = 0; o.fine = (uint8_t) std::lround ((ratio / 0.5 - 1.0) * 100.0); }
        else
        {
            int c = (int) ratio;
            o.coarse = (uint8_t) c;
            o.fine = (uint8_t) std::lround ((ratio / c - 1.0) * 100.0);
        }
        o.outputLevel = (uint8_t) level;
        o.rate = { (uint8_t) e.r1, (uint8_t) e.r2, (uint8_t) e.r3, (uint8_t) e.r4 };
        o.level = { (uint8_t) e.l1, (uint8_t) e.l2, (uint8_t) e.l3, (uint8_t) e.l4 };
        o.velocitySens = (uint8_t) vel;
        o.rateScaling = (uint8_t) rateScale;
        o.detune = (uint8_t) detune;
        o.ampModSens = (uint8_t) ams;
        return o;
    }

    OperatorData fixedOp (int range, int fine, int level, Eg e, int vel = 2)
    {
        auto o = op (1.0, level, e, vel, 0);
        o.fixedFrequency = 1;
        o.coarse = (uint8_t) range;   // 0 = 1 Hz, 1 = 10 Hz, 2 = 100 Hz, 3 = 1 kHz
        o.fine = (uint8_t) fine;
        return o;
    }

    // Keyboard level scaling: quieter towards the right (typical for bright modulators).
    OperatorData scaled (OperatorData o, int bp, int leftDepth, int rightDepth, int lc = 0, int rc = 0)
    {
        o.breakPoint = (uint8_t) bp; o.leftDepth = (uint8_t) leftDepth; o.rightDepth = (uint8_t) rightDepth;
        o.leftCurve = (uint8_t) lc; o.rightCurve = (uint8_t) rc;
        return o;
    }

    VoiceData voice (const char* name, int algorithm, int feedback, std::array<OperatorData, 6> ops,
                     int lfoSpeed = 35, int lfoDelay = 0, int pmd = 0, int amd = 0, int wave = 4, int pms = 3)
    {
        VoiceData v;
        v.name = name;
        v.algorithm = (uint8_t) (algorithm - 1);
        v.feedback = (uint8_t) feedback;
        v.op = ops;
        v.lfoSpeed = (uint8_t) lfoSpeed; v.lfoDelay = (uint8_t) lfoDelay;
        v.lfoPitchDepth = (uint8_t) pmd; v.lfoAmpDepth = (uint8_t) amd;
        v.lfoWave = (uint8_t) wave; v.pitchModSens = (uint8_t) pms;
        return v;
    }

    VoiceData withPitchEg (VoiceData v, Eg e)
    {
        v.pitchRate = { (uint8_t) e.r1, (uint8_t) e.r2, (uint8_t) e.r3, (uint8_t) e.r4 };
        v.pitchLevel = { (uint8_t) e.l1, (uint8_t) e.l2, (uint8_t) e.l3, (uint8_t) e.l4 };
        return v;
    }

    // Common envelopes.
    constexpr Eg organ   { 99, 80, 99, 75,  99, 99, 99, 0 };
    constexpr Eg pad     { 45, 30, 20, 48,  99, 95, 92, 0 };
    constexpr Eg slowPad { 30, 22, 20, 46,  99, 95, 92, 0 };

    std::vector<VoiceData> make()
    {
        std::vector<VoiceData> v;

        // 1 GLASS EP: the bright, bell-topped 80s ballad electric piano. Three pairs: a warm
        // body, a tine that "dings" and fades fast, and a third pair with a little bark.
        v.push_back (voice ("GLASS EP", 5, 6, {
            op (1, 99, { 96, 25, 25, 67, 99, 75, 0, 0 }, 2, 3, 9),
            scaled (op (1, 72, { 95, 50, 35, 78, 99, 75, 0, 0 }, 7, 3, 7), 39, 0, 14, 0, 0),
            op (1, 97, { 95, 20, 20, 50, 99, 95, 0, 0 }, 2, 3, 5),
            scaled (op (14, 78, { 99, 62, 30, 60, 99, 55, 0, 0 }, 7, 3, 7), 48, 0, 30, 0, 0),
            op (1, 95, { 95, 20, 20, 50, 99, 95, 0, 0 }, 0, 3, 10),
            op (1, 78, { 95, 29, 20, 50, 99, 95, 0, 0 }, 6, 3, 7) }, 34, 33, 0, 0, 4, 3));

        // 2 BALLAD EP: rounder and fuller, with a slow suitcase tremolo.
        v.push_back (voice ("BALLAD EP", 5, 4, {
            op (1, 99, { 96, 28, 25, 60, 99, 78, 0, 0 }, 2, 3, 5, 1),
            op (1, 80, { 95, 45, 32, 65, 99, 65, 0, 0 }, 7, 3, 7),
            op (1, 97, { 96, 28, 25, 60, 99, 78, 0, 0 }, 2, 3, 9, 1),
            scaled (op (3, 62, { 99, 55, 32, 60, 99, 45, 0, 0 }, 7, 3, 7), 48, 0, 25, 0, 0),
            op (0.5, 84, { 96, 30, 25, 60, 99, 75, 0, 0 }, 1, 3, 7),
            op (1, 70, { 99, 50, 30, 60, 99, 50, 0, 0 }, 6, 3, 7) }, 25, 0, 0, 14, 4, 0));

        // 3 BIG BRASS: four detuned carriers driven by a bright, swelling modulator.
        v.push_back (withPitchEg (voice ("BIG BRASS", 22, 7, {
            op (1, 99, { 62, 60, 99, 58, 99, 92, 96, 0 }, 1, 2, 6),
            op (1, 80, { 55, 45, 29, 58, 82, 95, 96, 0 }, 3, 2, 7),
            op (1, 98, { 62, 60, 99, 58, 99, 92, 96, 0 }, 1, 2, 8),
            op (1, 99, { 62, 60, 99, 58, 99, 92, 96, 0 }, 1, 2, 4),
            op (1, 97, { 62, 60, 99, 58, 99, 92, 96, 0 }, 1, 2, 10),
            op (1, 78, { 66, 36, 41, 58, 99, 96, 96, 0 }, 3, 2, 7) }, 37, 30, 6, 0, 4, 3),
            { 84, 95, 95, 60, 47, 50, 50, 50 }));

        // 4 BRASS STAB: short, punchy section hits with a bright blat on the attack.
        v.push_back (voice ("BRASS STAB", 22, 7, {
            op (1, 99, { 85, 55, 40, 68, 99, 85, 75, 0 }, 1, 2, 6),
            op (1, 78, { 80, 50, 40, 68, 99, 82, 72, 0 }, 4, 2, 7),
            op (1, 98, { 85, 55, 40, 68, 99, 85, 75, 0 }, 1, 2, 9),
            op (1, 97, { 85, 55, 40, 68, 99, 85, 75, 0 }, 1, 2, 4),
            op (2, 84, { 85, 55, 40, 68, 99, 80, 70, 0 }, 1, 2, 7),
            op (1, 84, { 90, 45, 50, 68, 99, 80, 70, 0 }, 4, 2, 7) }));

        // 5 STRINGS: a wide, saw-like section with delayed vibrato.
        v.push_back (voice ("STRINGS", 1, 6, {
            op (1, 99, { 45, 24, 20, 48, 99, 90, 85, 0 }, 1, 1, 4, 1),
            op (1, 78, { 50, 30, 20, 48, 90, 85, 80, 0 }, 2, 1, 10),
            op (1, 98, { 45, 24, 20, 48, 99, 90, 85, 0 }, 1, 1, 10, 1),
            op (1, 80, { 52, 30, 20, 48, 92, 85, 80, 0 }, 2, 1, 4),
            op (1, 70, { 52, 30, 20, 48, 92, 85, 80, 0 }, 1, 1, 7),
            op (1, 75, { 52, 30, 20, 48, 92, 85, 80, 0 }, 1, 1, 7) }, 30, 50, 6, 0, 4, 3));

        // 6 SLOW STRINGS: the same section swelling in slowly.
        v.push_back (voice ("SLOW STRNG", 1, 6, {
            op (1, 99, slowPad, 0, 1, 4, 1),
            op (1, 76, slowPad, 1, 1, 10),
            op (1, 98, slowPad, 0, 1, 10, 1),
            op (1, 78, slowPad, 1, 1, 4),
            op (1, 68, slowPad, 1, 1, 7),
            op (1, 74, slowPad, 1, 1, 7) }, 30, 60, 6, 0, 4, 3));

        // 7 ORCHESTRA: strings, brass and a low octave together.
        v.push_back (voice ("ORCHESTRA", 5, 6, {
            op (1, 99, pad, 1, 2, 5, 1),
            op (1, 76, pad, 2, 2, 9),
            op (1, 97, { 55, 45, 99, 50, 99, 92, 92, 0 }, 1, 2, 9),
            op (1, 86, { 50, 40, 99, 50, 85, 95, 92, 0 }, 3, 2, 7),
            op (0.5, 92, pad, 1, 2, 6),
            op (1, 72, pad, 2, 2, 7) }, 30, 45, 6, 0, 4, 3));

        // 8 FM PIANO: an acoustic-style piano with a hammer.
        v.push_back (voice ("FM PIANO", 5, 5, {
            op (1, 99, { 96, 30, 25, 55, 99, 82, 0, 0 }, 2, 4, 7),
            op (1, 80, { 95, 45, 30, 60, 99, 70, 0, 0 }, 6, 4, 7),
            op (1, 97, { 96, 30, 25, 55, 99, 82, 0, 0 }, 2, 4, 9),
            op (2, 68, { 98, 55, 30, 60, 99, 50, 0, 0 }, 6, 4, 7),
            op (2, 82, { 96, 35, 25, 55, 99, 75, 0, 0 }, 2, 4, 5),
            op (7, 65, { 99, 70, 40, 60, 99, 30, 0, 0 }, 7, 4, 7) }));

        // 9 HONKY PIANO: wide-detuned saloon piano.
        v.push_back (voice ("HONKY PNO", 5, 5, {
            op (1, 99, { 96, 30, 25, 55, 99, 82, 0, 0 }, 2, 4, 0),
            op (1, 82, { 95, 45, 30, 60, 99, 70, 0, 0 }, 6, 4, 7),
            op (1, 99, { 96, 30, 25, 55, 99, 82, 0, 0 }, 2, 4, 14),
            op (1, 80, { 95, 45, 30, 60, 99, 70, 0, 0 }, 6, 4, 7),
            op (2, 82, { 96, 35, 25, 55, 99, 75, 0, 0 }, 2, 4, 7),
            op (7, 65, { 99, 70, 40, 60, 99, 30, 0, 0 }, 7, 4, 7) }));

        // 10 CLAVI: funky, nasal clavinet.
        v.push_back (voice ("CLAVI", 5, 7, {
            op (1, 99, { 99, 40, 30, 70, 99, 80, 0, 0 }, 3, 3, 7),
            op (3, 86, { 99, 55, 35, 70, 99, 70, 0, 0 }, 5, 3, 7),
            op (2, 90, { 99, 40, 30, 70, 99, 80, 0, 0 }, 3, 3, 8),
            op (5, 80, { 99, 60, 35, 70, 99, 60, 0, 0 }, 5, 3, 7),
            op (1, 85, { 99, 40, 30, 70, 99, 80, 0, 0 }, 3, 3, 6),
            op (1, 92, { 99, 55, 35, 70, 99, 75, 0, 0 }, 5, 3, 7) }));

        // 11 HARPSICHORD: bright, plucked, with an octave.
        v.push_back (voice ("HARPSICORD", 5, 6, {
            op (1, 99, { 99, 40, 28, 70, 99, 80, 0, 0 }, 1, 3, 7),
            op (3, 84, { 99, 50, 32, 70, 99, 65, 0, 0 }, 2, 3, 7),
            op (2, 94, { 99, 40, 28, 70, 99, 80, 0, 0 }, 1, 3, 9),
            op (5, 82, { 99, 50, 32, 70, 99, 60, 0, 0 }, 2, 3, 7),
            op (4, 84, { 99, 48, 30, 70, 99, 65, 0, 0 }, 1, 3, 5),
            op (9, 74, { 99, 60, 32, 70, 99, 45, 0, 0 }, 2, 3, 7) }));

        // 12 NYLON GUITAR
        v.push_back (voice ("NYLON GTR", 5, 4, {
            op (1, 99, { 99, 34, 26, 60, 99, 82, 0, 0 }, 2, 3, 7),
            op (3, 72, { 99, 50, 30, 60, 99, 40, 0, 0 }, 6, 3, 7),
            op (1, 92, { 99, 34, 26, 60, 99, 82, 0, 0 }, 2, 3, 9),
            op (1, 78, { 99, 55, 35, 60, 99, 30, 0, 0 }, 6, 3, 7),
            op (2, 75, { 99, 45, 30, 60, 99, 55, 0, 0 }, 2, 3, 5),
            op (5, 62, { 99, 70, 40, 60, 99, 20, 0, 0 }, 6, 3, 7) }));

        // 13 SYNTH LEAD: three detuned saw-like pairs, vibrato after a moment.
        v.push_back (voice ("SYNTH LEAD", 5, 7, {
            op (1, 99, { 99, 70, 99, 68, 99, 92, 92, 0 }, 1, 2, 3),
            op (1, 76, { 99, 70, 99, 68, 99, 90, 90, 0 }, 2, 2, 7),
            op (1, 97, { 99, 70, 99, 68, 99, 92, 92, 0 }, 1, 2, 11),
            op (1, 78, { 99, 70, 99, 68, 99, 90, 90, 0 }, 2, 2, 7),
            op (1, 96, { 99, 70, 99, 68, 99, 92, 92, 0 }, 1, 2, 7),
            op (1, 80, { 99, 70, 99, 68, 99, 90, 90, 0 }, 2, 2, 7) }, 35, 40, 8, 0, 4, 4));

        // 14 SLAP BASS: thumb thump plus a bright slap that dies fast.
        v.push_back (voice ("SLAP BASS", 16, 6, {
            op (1, 99, { 99, 38, 28, 70, 99, 85, 0, 0 }, 3, 2, 7),
            op (1, 86, { 99, 60, 40, 70, 99, 60, 0, 0 }, 6, 2, 7),
            op (3, 78, { 99, 75, 50, 70, 99, 30, 0, 0 }, 7, 2, 7),
            op (7, 60, { 99, 75, 50, 70, 99, 30, 0, 0 }, 6, 2, 7),
            op (0.5, 74, { 99, 50, 35, 70, 99, 60, 0, 0 }, 4, 2, 7),
            op (1, 80, { 99, 55, 40, 70, 99, 70, 0, 0 }, 4, 2, 7) }));

        // 15 SOLID BASS: the round, punchy 80s pop bass, doubled with a sub octave.
        v.push_back (voice ("SOLID BASS", 5, 7, {
            op (0.5, 99, { 99, 40, 30, 72, 99, 85, 0, 0 }, 2, 2, 7),
            op (0.5, 90, { 99, 55, 35, 72, 99, 60, 0, 0 }, 5, 2, 7),
            op (1, 88, { 99, 40, 30, 72, 99, 80, 0, 0 }, 2, 2, 8),
            op (1, 84, { 99, 60, 40, 72, 99, 50, 0, 0 }, 6, 2, 7),
            op (0.5, 90, { 99, 40, 30, 72, 99, 85, 0, 0 }, 2, 2, 5),
            op (0.5, 82, { 99, 50, 35, 72, 99, 65, 0, 0 }, 5, 2, 7) }));

        // 16 WOOD BASS: upright bass.
        v.push_back (voice ("WOOD BASS", 5, 2, {
            op (0.5, 99, { 98, 35, 25, 65, 99, 80, 0, 0 }, 2, 2, 7),
            op (0.5, 78, { 99, 55, 35, 65, 99, 55, 0, 0 }, 6, 2, 7),
            op (1, 80, { 98, 35, 25, 65, 99, 78, 0, 0 }, 2, 2, 8),
            op (2, 66, { 99, 65, 40, 65, 99, 35, 0, 0 }, 6, 2, 7),
            op (0.5, 72, { 96, 30, 25, 65, 99, 80, 0, 0 }, 1, 2, 6),
            op (1, 60, { 99, 70, 40, 65, 99, 30, 0, 0 }, 6, 2, 7) }));

        // 17 ORGAN: drawbar organ with a touch of rotary wobble.
        v.push_back (voice ("ORGAN", 32, 0, {
            op (0.5, 92, organ, 0, 0, 7),
            op (1, 99, organ, 0, 0, 8, 1),
            op (1.5, 86, organ, 0, 0, 6),
            op (2, 92, organ, 0, 0, 7, 1),
            op (3, 82, organ, 0, 0, 9),
            op (4, 84, organ, 0, 0, 5, 1) }, 40, 0, 2, 8, 4, 1));

        // 18 PIPE ORGAN: church organ with a reedy top.
        v.push_back (voice ("PIPE ORGAN", 32, 4, {
            op (0.5, 95, { 70, 60, 99, 58, 99, 99, 99, 0 }, 0, 0, 7),
            op (1, 99, { 70, 60, 99, 58, 99, 99, 99, 0 }, 0, 0, 9),
            op (2, 92, { 70, 60, 99, 58, 99, 99, 99, 0 }, 0, 0, 5),
            op (3, 84, { 70, 60, 99, 58, 99, 99, 99, 0 }, 0, 0, 7),
            op (4, 86, { 70, 60, 99, 58, 99, 99, 99, 0 }, 0, 0, 8),
            op (8, 78, { 70, 60, 99, 58, 99, 99, 99, 0 }, 0, 0, 6) }, 30, 0, 0, 0, 4, 0));

        // 19 VIBES: vibraphone with motor tremolo.
        v.push_back (voice ("VIBES", 5, 0, {
            op (1, 99, { 99, 30, 25, 48, 99, 80, 0, 0 }, 3, 3, 7, 2),
            op (4, 70, { 99, 45, 30, 48, 99, 50, 0, 0 }, 5, 3, 7),
            op (1, 94, { 99, 30, 25, 48, 99, 80, 0, 0 }, 3, 3, 9, 2),
            op (10, 62, { 99, 70, 40, 48, 99, 20, 0, 0 }, 6, 3, 7),
            op (4, 70, { 99, 55, 35, 48, 99, 40, 0, 0 }, 3, 3, 7, 2),
            op (1, 55, { 99, 60, 35, 48, 99, 30, 0, 0 }, 5, 3, 7) }, 33, 0, 0, 30, 4, 0));

        // 20 MARIMBA: woody mallet.
        v.push_back (voice ("MARIMBA", 5, 0, {
            op (1, 99, { 99, 40, 30, 60, 99, 80, 0, 0 }, 3, 2, 7),
            op (4, 74, { 99, 75, 45, 60, 99, 15, 0, 0 }, 6, 2, 7),
            op (4, 70, { 99, 50, 35, 60, 99, 60, 0, 0 }, 3, 2, 7),
            op (1, 50, { 99, 70, 40, 60, 99, 20, 0, 0 }, 5, 2, 7),
            op (1, 90, { 99, 40, 30, 60, 99, 80, 0, 0 }, 3, 2, 9),
            op (10, 60, { 99, 80, 50, 60, 99, 10, 0, 0 }, 6, 2, 7) }));

        // 21 KOTO: plucked Japanese harp that settles into pitch.
        v.push_back (withPitchEg (voice ("KOTO", 5, 6, {
            op (1, 99, { 99, 36, 26, 60, 99, 80, 0, 0 }, 2, 3, 7),
            op (3, 82, { 99, 55, 35, 60, 99, 45, 0, 0 }, 6, 3, 7),
            op (1, 90, { 99, 36, 26, 60, 99, 80, 0, 0 }, 2, 3, 9),
            op (1, 78, { 99, 55, 35, 60, 99, 40, 0, 0 }, 6, 3, 7),
            op (2, 70, { 99, 45, 30, 60, 99, 55, 0, 0 }, 2, 3, 5),
            op (5, 64, { 99, 70, 40, 60, 99, 25, 0, 0 }, 6, 3, 7) }),
            { 99, 70, 99, 99, 54, 50, 50, 50 }));

        // 22 FLUTE: breathy flute with delayed vibrato.
        v.push_back (voice ("FLUTE", 16, 7, {
            op (1, 99, { 55, 40, 99, 60, 99, 96, 96, 0 }, 2, 2, 7),
            op (1, 64, { 60, 40, 99, 60, 99, 90, 85, 0 }, 3, 2, 7),
            op (2, 52, { 70, 40, 99, 60, 99, 85, 80, 0 }, 3, 2, 7),
            op (1, 40, { 70, 40, 99, 60, 99, 85, 80, 0 }, 2, 2, 7),
            fixedOp (3, 50, 44, { 80, 50, 99, 60, 99, 70, 60, 0 }, 3),
            op (1, 85, { 99, 40, 99, 60, 99, 80, 70, 0 }, 2, 2, 7) }, 34, 55, 7, 0, 4, 3));

        // 23 HARMONICA: reedy, breath-sensitive.
        v.push_back (voice ("HARMONICA", 18, 7, {
            op (1, 99, { 70, 50, 99, 65, 99, 92, 92, 0 }, 3, 2, 7),
            op (2, 70, { 70, 50, 99, 65, 99, 90, 88, 0 }, 4, 2, 7),
            op (1, 82, { 70, 50, 99, 65, 99, 90, 88, 0 }, 4, 2, 7),
            op (3, 68, { 70, 50, 99, 65, 99, 90, 85, 0 }, 4, 2, 7),
            op (1, 60, { 70, 50, 99, 65, 99, 90, 85, 0 }, 3, 2, 7),
            op (5, 50, { 70, 50, 99, 65, 99, 90, 85, 0 }, 3, 2, 7) }, 38, 40, 8, 6, 4, 3));

        // 24 TUBE BELLS: tubular bells with a low hum.
        v.push_back (voice ("TUBE BELLS", 5, 7, {
            op (1, 95, { 99, 22, 20, 45, 99, 70, 0, 0 }, 2, 2, 7),
            op (3.5, 78, { 99, 30, 20, 45, 99, 60, 0, 0 }, 2, 2, 7),
            op (1, 95, { 99, 22, 20, 45, 99, 70, 0, 0 }, 2, 2, 10),
            op (3.5, 79, { 99, 30, 20, 45, 99, 60, 0, 0 }, 2, 2, 4),
            op (0.5, 99, { 99, 35, 25, 45, 99, 60, 0, 0 }, 2, 2, 7),
            fixedOp (2, 0, 80, { 99, 70, 40, 45, 99, 0, 0, 0 }, 2) }));

        // 25 STEEL DRUM
        v.push_back (voice ("STEEL DRUM", 5, 4, {
            op (1, 99, { 99, 36, 28, 55, 99, 80, 0, 0 }, 3, 3, 7),
            op (2, 74, { 99, 55, 35, 55, 99, 40, 0, 0 }, 5, 3, 7),
            op (2, 84, { 99, 40, 28, 55, 99, 75, 0, 0 }, 3, 3, 8),
            op (3.5, 66, { 99, 60, 40, 55, 99, 35, 0, 0 }, 5, 3, 7),
            op (3, 70, { 99, 45, 30, 55, 99, 65, 0, 0 }, 3, 3, 6),
            op (1, 72, { 99, 65, 40, 55, 99, 25, 0, 0 }, 5, 3, 7) }));

        // 26 TIMPANI: low drum with a falling pitch and a mallet thud.
        v.push_back (withPitchEg (voice ("TIMPANI", 16, 7, {
            op (0.5, 99, { 99, 38, 30, 50, 99, 70, 0, 0 }, 3, 0, 7),
            op (0.5, 74, { 99, 60, 40, 50, 99, 40, 0, 0 }, 5, 0, 7),
            op (1.4, 66, { 99, 70, 40, 50, 99, 30, 0, 0 }, 5, 0, 7),
            op (2.3, 58, { 99, 75, 40, 50, 99, 20, 0, 0 }, 5, 0, 7),
            op (0.5, 60, { 99, 60, 40, 50, 99, 40, 0, 0 }, 5, 0, 7),
            op (1, 80, { 99, 85, 50, 50, 99, 10, 0, 0 }, 5, 0, 7) }),
            { 99, 60, 99, 99, 56, 50, 50, 50 }));

        // 27 CHOIR: soft "aah" voices.
        v.push_back (voice ("CHOIR", 5, 3, {
            op (1, 99, { 40, 30, 20, 48, 99, 95, 92, 0 }, 1, 1, 6, 1),
            op (1, 66, { 40, 30, 20, 48, 99, 90, 85, 0 }, 2, 1, 7),
            op (3, 84, { 40, 30, 20, 48, 99, 92, 88, 0 }, 1, 1, 9),
            op (1, 60, { 40, 30, 20, 48, 99, 90, 85, 0 }, 2, 1, 7),
            op (1, 96, { 40, 30, 20, 48, 99, 95, 92, 0 }, 1, 1, 4, 1),
            op (2, 62, { 40, 30, 20, 48, 99, 90, 85, 0 }, 2, 1, 7) }, 30, 45, 8, 6, 4, 2));

        // 28 CHIME PAD: bell partials over a soft pad.
        v.push_back (voice ("CHIME PAD", 22, 3, {
            op (1, 96, pad, 1, 1, 6),
            op (1, 70, pad, 1, 1, 7),
            op (1, 92, pad, 1, 1, 9),
            op (4, 86, { 99, 35, 25, 48, 99, 55, 0, 0 }, 3, 2, 7),
            op (1, 90, pad, 1, 1, 5),
            op (3.5, 66, { 99, 40, 25, 48, 99, 60, 0, 0 }, 3, 2, 7) }, 30, 40, 6, 0, 4, 2));

        // 29 ICE BELLS: glassy, crystal-clear bells (Friiz7's signature).
        v.push_back (voice ("ICE BELLS", 5, 5, {
            op (1, 97, { 99, 28, 22, 45, 99, 70, 0, 0 }, 3, 2, 7),
            op (3.5, 80, { 99, 35, 25, 45, 99, 60, 0, 0 }, 4, 2, 7),
            op (2, 92, { 99, 28, 22, 45, 99, 70, 0, 0 }, 3, 2, 9),
            op (5.2, 74, { 99, 40, 25, 45, 99, 55, 0, 0 }, 4, 2, 7),
            op (4, 86, { 99, 32, 22, 45, 99, 65, 0, 0 }, 3, 2, 5),
            op (13, 66, { 99, 45, 25, 45, 99, 50, 0, 0 }, 4, 2, 7) }));

        // 30 FROST PAD: slow, airy pad with a slow shimmer.
        v.push_back (voice ("FROST PAD", 1, 6, {
            op (1, 99, slowPad, 0, 1, 5, 1),
            op (3, 66, { 25, 20, 20, 46, 92, 88, 85, 0 }, 1, 1, 7),
            op (1, 97, slowPad, 0, 1, 10, 1),
            op (2, 64, { 26, 20, 20, 46, 92, 88, 85, 0 }, 1, 1, 7),
            op (7, 52, { 26, 20, 20, 46, 92, 88, 85, 0 }, 1, 1, 7),
            op (1, 60, { 26, 20, 20, 46, 92, 88, 85, 0 }, 1, 1, 7) }, 22, 40, 6, 12, 0, 2));

        // 31 SYNTH BRASS: three detuned saw-like pairs with a filter-like swell.
        v.push_back (voice ("SYN BRASS", 5, 7, {
            op (1, 99, { 60, 45, 99, 55, 99, 92, 92, 0 }, 1, 2, 3),
            op (1, 78, { 45, 35, 99, 55, 85, 99, 90, 0 }, 3, 2, 7),
            op (1, 97, { 60, 45, 99, 55, 99, 92, 92, 0 }, 1, 2, 11),
            op (1, 76, { 45, 35, 99, 55, 85, 99, 90, 0 }, 3, 2, 7),
            op (1, 96, { 60, 45, 99, 55, 99, 92, 92, 0 }, 1, 2, 7),
            op (1, 80, { 45, 35, 99, 55, 85, 99, 90, 0 }, 3, 2, 7) }, 35, 30, 5, 0, 4, 3));

        // 32 STORM: noise-like wind made with heavy feedback and a slow pitch sweep.
        v.push_back (withPitchEg (voice ("STORM", 1, 7, {
            op (1, 99, { 30, 20, 30, 45, 99, 90, 80, 0 }, 0, 0, 7),
            op (7, 99, { 30, 20, 30, 45, 99, 90, 80, 0 }, 0, 0, 7),
            op (1, 90, { 30, 20, 30, 45, 99, 90, 80, 0 }, 0, 0, 7),
            op (11, 99, { 30, 20, 30, 45, 99, 90, 80, 0 }, 0, 0, 7),
            op (13, 99, { 30, 20, 30, 45, 99, 90, 80, 0 }, 0, 0, 7),
            op (17, 99, { 99, 60, 99, 45, 99, 90, 90, 0 }, 0, 0, 7) }, 15, 0, 20, 30, 5, 5),
            { 20, 20, 20, 20, 70, 40, 60, 50 }));

        return v;
    }
}

const std::vector<VoiceData>& internalVoices()
{
    static const std::vector<VoiceData> voices = make();
    return voices;
}
} // namespace friiz
