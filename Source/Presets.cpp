#include "Presets.h"
#include <cmath>

// Friiz7's own 32 voices, programmed from scratch in the spirit of the classic 1983 factory
// sounds: electric pianos, brass, basses, bells, mallets, plucks, organs and pads.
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

    OperatorData off() { return op (1.0, 0, { 99, 99, 99, 99, 0, 0, 0, 0 }, 0, 0); }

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
    constexpr Eg pad     { 45, 30, 20, 40,  99, 95, 92, 0 };
    constexpr Eg piano   { 96, 30, 22, 60,  99, 82, 0, 0 };
    constexpr Eg pluck   { 99, 45, 28, 60,  99, 70, 0, 0 };
    constexpr Eg ping    { 99, 72, 40, 65,  99, 40, 0, 0 };
    constexpr Eg hold    { 99, 60, 99, 70,  99, 90, 90, 0 };

    std::vector<VoiceData> make()
    {
        std::vector<VoiceData> v;

        // 1 GLASS EP: the bright, bell-topped 80s ballad electric piano.
        v.push_back (voice ("GLASS EP", 5, 6, {
            scaled (op (1, 98, { 96, 25, 25, 67, 99, 75, 0, 0 }, 2, 3, 10), 39, 0, 10),
            scaled (op (1, 58, { 95, 50, 35, 78, 99, 75, 0, 0 }, 7, 3, 4), 39, 0, 20, 0, 1),
            op (1, 96, { 95, 20, 20, 50, 99, 95, 0, 0 }, 2, 3, 4),
            scaled (op (14, 76, { 95, 29, 20, 50, 99, 95, 0, 0 }, 7, 3, 7), 41, 0, 19),
            op (1, 94, { 95, 20, 20, 50, 99, 95, 0, 0 }, 0, 3, 11),
            op (1, 75, { 95, 29, 20, 50, 99, 95, 0, 0 }, 6, 3, 3) }, 34, 33, 0, 0, 4, 3));

        // 2 BALLAD EP: warmer and rounder, less bell.
        v.push_back (voice ("BALLAD EP", 5, 3, {
            op (1, 99, piano, 2, 3, 6),
            op (1, 62, { 92, 40, 30, 70, 99, 70, 0, 0 }, 6, 3, 8),
            op (1, 97, piano, 2, 3, 9),
            scaled (op (7, 54, { 98, 50, 35, 70, 99, 50, 0, 0 }, 7, 3), 45, 0, 25),
            op (0.5, 80, piano, 1, 3, 7),
            op (1, 52, ping, 5, 3, 5) }, 30, 40, 4, 0, 4, 2));

        // 3 POWER BRASS: the big unison brass with a pitch blip on the attack.
        v.push_back (withPitchEg (voice ("BIG BRASS", 22, 7, {
            op (1, 98, { 72, 76, 99, 71, 99, 88, 96, 0 }, 1, 2, 7),
            op (1, 86, { 62, 51, 29, 71, 82, 95, 96, 0 }, 3, 2, 8),
            op (1, 98, { 72, 76, 99, 71, 99, 88, 96, 0 }, 1, 2, 9),
            op (1, 99, { 72, 76, 99, 71, 99, 88, 96, 0 }, 1, 2, 5),
            op (1, 97, { 72, 76, 99, 71, 99, 88, 96, 0 }, 1, 2, 6),
            op (1, 81, { 77, 36, 41, 71, 99, 98, 98, 0 }, 3, 2, 7) }, 37, 0, 5, 0, 4, 3),
            { 84, 95, 95, 60, 49, 50, 50, 50 }));

        // 4 BRASS STAB: short and punchy for riffs.
        v.push_back (voice ("BRASS STAB", 18, 5, {
            op (1, 99, { 85, 50, 40, 70, 99, 90, 75, 0 }, 1, 2, 7),
            op (1, 78, { 80, 55, 40, 70, 99, 85, 70, 0 }, 4, 2, 9),
            op (1, 74, { 75, 60, 40, 70, 99, 80, 60, 0 }, 4, 2, 5),
            op (2, 60, { 82, 60, 40, 70, 99, 70, 50, 0 }, 4, 2, 7),
            op (1, 55, { 80, 60, 40, 70, 99, 70, 50, 0 }, 3, 2, 7),
            op (3, 50, { 90, 70, 40, 70, 99, 60, 40, 0 }, 3, 2, 7) }));

        // 5 STRINGS: slow, wide section with gentle vibrato.
        v.push_back (voice ("STRINGS", 2, 7, {
            op (1, 99, { 45, 24, 20, 41, 99, 85, 70, 0 }, 1, 1, 7, 1),
            op (1, 77, { 75, 71, 20, 40, 82, 92, 74, 0 }, 2, 1, 7),
            op (1, 98, { 44, 45, 20, 54, 99, 85, 82, 0 }, 1, 1, 10, 1),
            op (1, 77, { 70, 66, 20, 40, 82, 92, 70, 0 }, 1, 1, 4),
            op (3, 63, { 70, 25, 20, 40, 82, 92, 70, 0 }, 1, 1, 7),
            op (14, 49, { 99, 40, 20, 40, 82, 75, 60, 0 }, 1, 1, 7) }, 30, 50, 8, 0, 4, 2));

        // 6 SLOW STRINGS: a soft pad that swells in.
        v.push_back (voice ("SLOW STRNG", 1, 5, {
            op (1, 99, { 32, 20, 20, 30, 99, 95, 92, 0 }, 0, 1, 6, 1),
            op (2, 66, { 30, 25, 20, 30, 90, 85, 80, 0 }, 1, 1, 8),
            op (1, 98, { 30, 20, 20, 30, 99, 95, 92, 0 }, 0, 1, 9, 1),
            op (1, 70, { 32, 25, 20, 30, 90, 85, 80, 0 }, 1, 1, 5),
            op (3, 55, { 35, 25, 20, 30, 90, 85, 80, 0 }, 1, 1, 7),
            op (1, 60, { 35, 25, 20, 30, 90, 85, 80, 0 }, 1, 1, 7) }, 28, 60, 10, 0, 4, 2));

        // 7 ORCHESTRA: strings and brass together.
        v.push_back (voice ("ORCHESTRA", 15, 4, {
            op (1, 99, { 55, 30, 20, 45, 99, 90, 85, 0 }, 1, 2, 6),
            op (1, 74, { 60, 40, 20, 45, 99, 85, 80, 0 }, 3, 2, 8),
            op (1, 97, { 75, 60, 20, 45, 99, 90, 85, 0 }, 1, 2, 9),
            op (1, 76, { 70, 50, 20, 45, 99, 85, 80, 0 }, 3, 2, 5),
            op (3, 60, { 70, 50, 20, 45, 99, 85, 80, 0 }, 2, 2, 7),
            op (2, 58, { 70, 50, 20, 45, 99, 85, 80, 0 }, 2, 2, 7) }, 30, 45, 6, 0, 4, 2));

        // 8 FM PIANO: an acoustic-style piano.
        v.push_back (voice ("FM PIANO", 19, 6, {
            op (1, 99, piano, 2, 4, 7),
            op (1, 70, { 95, 40, 30, 60, 99, 70, 0, 0 }, 6, 4, 8),
            op (2, 62, { 98, 60, 30, 60, 99, 50, 0, 0 }, 5, 4, 7),
            op (1, 96, piano, 2, 4, 9),
            op (2, 85, { 96, 40, 25, 60, 99, 70, 0, 0 }, 3, 4, 5),
            op (5, 55, { 99, 70, 30, 60, 99, 40, 0, 0 }, 6, 4, 7) }));

        // 9 HONKY PIANO: detuned saloon piano.
        v.push_back (voice ("HONKY PNO", 5, 5, {
            op (1, 99, piano, 2, 4, 2),
            op (1, 68, { 95, 40, 30, 60, 99, 70, 0, 0 }, 6, 4, 7),
            op (1, 99, piano, 2, 4, 13),
            op (3, 60, { 98, 60, 30, 60, 99, 50, 0, 0 }, 6, 4, 7),
            op (2, 80, piano, 2, 4, 7),
            op (1, 60, ping, 5, 4, 7) }));

        // 10 CLAVI: funky clavinet.
        v.push_back (voice ("CLAVI", 5, 6, {
            op (1, 99, { 99, 60, 30, 75, 99, 75, 0, 0 }, 3, 3, 7),
            op (3, 75, { 99, 50, 40, 75, 99, 60, 0, 0 }, 6, 3, 7),
            op (2, 92, { 99, 60, 30, 75, 99, 70, 0, 0 }, 3, 3, 8),
            op (5, 70, { 99, 60, 40, 75, 99, 50, 0, 0 }, 6, 3, 7),
            op (1, 80, { 99, 60, 30, 75, 99, 70, 0, 0 }, 3, 3, 6),
            op (7, 62, { 99, 70, 40, 75, 99, 40, 0, 0 }, 6, 3, 7) }));

        // 11 HARPSICHORD
        v.push_back (voice ("HARPSICORD", 5, 6, {
            op (1, 99, { 99, 40, 28, 70, 99, 70, 0, 0 }, 1, 3, 7),
            op (3, 78, { 99, 50, 30, 70, 99, 60, 0, 0 }, 2, 3, 7),
            op (2, 92, { 99, 40, 28, 70, 99, 70, 0, 0 }, 1, 3, 9),
            op (5, 76, { 99, 50, 30, 70, 99, 55, 0, 0 }, 2, 3, 7),
            op (4, 80, { 99, 45, 30, 70, 99, 60, 0, 0 }, 1, 3, 5),
            op (9, 68, { 99, 60, 30, 70, 99, 40, 0, 0 }, 2, 3, 7) }));

        // 12 NYLON GUITAR
        v.push_back (voice ("NYLON GTR", 8, 3, {
            op (1, 99, { 99, 40, 25, 60, 99, 70, 0, 0 }, 2, 3, 7),
            op (3, 70, { 99, 50, 30, 60, 99, 50, 0, 0 }, 5, 3, 7),
            op (1, 94, { 99, 35, 25, 60, 99, 75, 0, 0 }, 2, 3, 9),
            op (2, 60, { 99, 60, 30, 60, 99, 40, 0, 0 }, 5, 3, 7),
            op (1, 55, { 99, 60, 30, 60, 99, 40, 0, 0 }, 5, 3, 7),
            op (5, 50, { 99, 70, 30, 60, 99, 30, 0, 0 }, 5, 3, 7) }));

        // 13 SYNTH LEAD: bright mono-style lead with vibrato on the mod wheel.
        v.push_back (voice ("SYNTH LEAD", 18, 7, {
            op (1, 99, hold, 1, 2, 7),
            op (1, 80, hold, 2, 2, 8),
            op (2, 70, hold, 2, 2, 7),
            op (1, 72, hold, 2, 2, 6),
            op (3, 60, hold, 2, 2, 7),
            op (1, 70, hold, 2, 2, 7) }, 40, 30, 0, 0, 4, 4));

        // 14 SLAP BASS: the hard-plucked bass.
        v.push_back (voice ("SLAP BASS", 16, 6, {
            op (1, 99, { 99, 50, 30, 70, 99, 80, 0, 0 }, 3, 2, 7),
            op (1, 85, { 99, 60, 40, 70, 99, 60, 0, 0 }, 6, 2, 7),
            op (3, 68, { 99, 75, 40, 70, 99, 40, 0, 0 }, 6, 2, 7),
            op (5, 50, { 99, 80, 40, 70, 99, 30, 0, 0 }, 4, 2, 7),
            op (0.5, 70, { 99, 60, 40, 70, 99, 50, 0, 0 }, 4, 2, 7),
            op (1, 75, { 99, 70, 40, 70, 99, 50, 0, 0 }, 4, 2, 7) }));

        // 15 SOLID BASS: the round, punchy 80s pop bass.
        v.push_back (voice ("SOLID BASS", 16, 7, {
            op (0.5, 99, { 99, 40, 28, 70, 99, 85, 0, 0 }, 2, 2, 7),
            op (0.5, 82, { 99, 55, 35, 70, 99, 60, 0, 0 }, 5, 2, 7),
            op (1, 60, { 99, 70, 40, 70, 99, 40, 0, 0 }, 4, 2, 7),
            op (1, 50, { 99, 70, 40, 70, 99, 40, 0, 0 }, 4, 2, 7),
            op (1.5, 55, { 99, 80, 40, 70, 99, 30, 0, 0 }, 4, 2, 7),
            op (0.5, 72, { 99, 60, 40, 70, 99, 50, 0, 0 }, 4, 2, 7) }));

        // 16 WOOD BASS: upright bass.
        v.push_back (voice ("WOOD BASS", 5, 2, {
            op (0.5, 99, { 98, 35, 25, 70, 99, 80, 0, 0 }, 2, 2, 7),
            op (0.5, 72, { 99, 55, 35, 70, 99, 55, 0, 0 }, 5, 2, 7),
            op (1, 78, { 99, 45, 30, 70, 99, 60, 0, 0 }, 2, 2, 8),
            op (2, 58, { 99, 70, 40, 70, 99, 40, 0, 0 }, 5, 2, 7),
            off(), off() }));

        // 17 ORGAN: drawbar-style organ (all six operators as sine drawbars).
        v.push_back (voice ("ORGAN", 32, 0, {
            op (0.5, 92, organ, 0, 0, 7),
            op (1, 99, organ, 0, 0, 8),
            op (1.5, 86, organ, 0, 0, 6),
            op (2, 90, organ, 0, 0, 7),
            op (3, 82, organ, 0, 0, 7),
            op (4, 80, organ, 0, 0, 7) }, 40, 0, 0, 0, 4, 0));

        // 18 PIPE ORGAN: church organ.
        v.push_back (voice ("PIPE ORGAN", 32, 4, {
            op (0.5, 95, { 70, 60, 99, 60, 99, 99, 99, 0 }, 0, 0, 7),
            op (1, 99, { 70, 60, 99, 60, 99, 99, 99, 0 }, 0, 0, 9),
            op (2, 92, { 70, 60, 99, 60, 99, 99, 99, 0 }, 0, 0, 5),
            op (3, 84, { 70, 60, 99, 60, 99, 99, 99, 0 }, 0, 0, 7),
            op (4, 86, { 70, 60, 99, 60, 99, 99, 99, 0 }, 0, 0, 7),
            op (8, 76, { 70, 60, 99, 60, 99, 99, 99, 0 }, 0, 0, 7) }, 30, 0, 0, 0, 4, 0));

        // 19 VIBES: vibraphone with tremolo.
        v.push_back (voice ("VIBES", 29, 0, {
            op (1, 99, { 99, 30, 25, 50, 99, 80, 0, 0 }, 3, 3, 7, 2),
            op (4, 75, { 99, 40, 30, 50, 99, 60, 0, 0 }, 3, 3, 7, 2),
            op (1, 96, { 99, 30, 25, 50, 99, 80, 0, 0 }, 3, 3, 8, 2),
            op (3, 60, { 99, 60, 30, 50, 99, 30, 0, 0 }, 6, 3, 7),
            op (10, 70, { 99, 60, 30, 50, 99, 30, 0, 0 }, 6, 3, 7),
            op (1, 60, { 99, 60, 30, 50, 99, 30, 0, 0 }, 6, 3, 7) }, 42, 0, 0, 30, 4, 0));

        // 20 MARIMBA
        v.push_back (voice ("MARIMBA", 7, 0, {
            op (1, 99, { 99, 50, 35, 60, 99, 60, 0, 0 }, 3, 4, 7),
            op (4, 78, { 99, 75, 50, 60, 99, 20, 0, 0 }, 6, 4, 7),
            op (1, 94, { 99, 50, 35, 60, 99, 60, 0, 0 }, 3, 4, 8),
            op (10, 60, { 99, 80, 50, 60, 99, 10, 0, 0 }, 6, 4, 7),
            op (3, 55, { 99, 80, 50, 60, 99, 10, 0, 0 }, 6, 4, 7),
            op (1, 50, { 99, 80, 50, 60, 99, 10, 0, 0 }, 6, 4, 7) }));

        // 21 KOTO: plucked Japanese harp with a bend at the start.
        v.push_back (withPitchEg (voice ("KOTO", 2, 6, {
            op (1, 99, { 99, 45, 28, 60, 99, 70, 0, 0 }, 2, 3, 7),
            op (3, 78, { 99, 55, 35, 60, 99, 50, 0, 0 }, 5, 3, 7),
            op (1, 92, { 99, 45, 28, 60, 99, 70, 0, 0 }, 2, 3, 8),
            op (2, 64, { 99, 60, 35, 60, 99, 40, 0, 0 }, 5, 3, 7),
            op (5, 55, { 99, 70, 35, 60, 99, 30, 0, 0 }, 5, 3, 7),
            op (1, 60, { 99, 70, 35, 60, 99, 30, 0, 0 }, 5, 3, 7) }),
            { 99, 70, 99, 99, 54, 50, 50, 50 }));

        // 22 FLUTE: breathy flute with delayed vibrato.
        v.push_back (voice ("FLUTE", 16, 7, {
            op (1, 99, { 60, 40, 99, 65, 99, 95, 95, 0 }, 2, 2, 7),
            op (1, 62, { 70, 40, 99, 65, 99, 90, 85, 0 }, 3, 2, 7),
            op (2, 40, { 80, 40, 99, 65, 99, 80, 70, 0 }, 3, 2, 7),
            op (1, 30, hold, 2, 2, 7),
            fixedOp (3, 50, 38, { 80, 50, 99, 65, 99, 70, 60, 0 }, 3),
            op (1, 52, hold, 2, 2, 7) }, 36, 60, 8, 0, 4, 3));

        // 23 HARMONICA
        v.push_back (voice ("HARMONICA", 18, 6, {
            op (1, 99, { 70, 50, 99, 70, 99, 92, 92, 0 }, 3, 2, 7),
            op (1, 74, { 70, 50, 99, 70, 99, 90, 88, 0 }, 4, 2, 7),
            op (3, 62, { 70, 50, 99, 70, 99, 90, 85, 0 }, 4, 2, 7),
            op (2, 66, { 70, 50, 99, 70, 99, 90, 85, 0 }, 4, 2, 7),
            op (1, 60, { 70, 50, 99, 70, 99, 90, 85, 0 }, 3, 2, 7),
            op (5, 50, { 70, 50, 99, 70, 99, 90, 85, 0 }, 3, 2, 7) }, 38, 40, 6, 10, 4, 3));

        // 24 TUBE BELLS: tubular bells.
        v.push_back (voice ("TUBE BELLS", 5, 7, {
            op (1, 95, { 95, 33, 71, 25, 99, 0, 32, 0 }, 2, 2, 7),
            op (3.5, 78, { 98, 12, 71, 28, 99, 0, 32, 0 }, 2, 2, 7),
            op (1, 95, { 95, 33, 71, 25, 99, 0, 32, 0 }, 2, 2, 9),
            op (3.5, 79, { 98, 12, 71, 28, 99, 0, 32, 0 }, 2, 2, 5),
            op (0.5, 99, { 76, 78, 71, 70, 99, 0, 0, 0 }, 2, 2, 7),
            fixedOp (2, 0, 85, { 98, 91, 0, 28, 99, 0, 0, 0 }, 2) }));

        // 25 STEEL DRUM
        v.push_back (voice ("STEEL DRUM", 5, 4, {
            op (1, 99, { 99, 45, 30, 60, 99, 65, 0, 0 }, 3, 3, 7),
            op (2.3, 72, { 99, 60, 40, 60, 99, 40, 0, 0 }, 5, 3, 7),
            op (2, 88, { 99, 50, 30, 60, 99, 60, 0, 0 }, 3, 3, 7),
            op (3.2, 64, { 99, 60, 40, 60, 99, 40, 0, 0 }, 5, 3, 7),
            op (4, 72, { 99, 55, 30, 60, 99, 50, 0, 0 }, 3, 3, 7),
            op (5.2, 56, { 99, 60, 40, 60, 99, 30, 0, 0 }, 5, 3, 7) }));

        // 26 TIMPANI: low drum with a falling pitch.
        v.push_back (withPitchEg (voice ("TIMPANI", 16, 6, {
            op (0.5, 99, { 99, 32, 30, 50, 99, 70, 0, 0 }, 3, 0, 7),
            op (0.5, 70, { 99, 60, 40, 50, 99, 40, 0, 0 }, 5, 0, 7),
            op (1.4, 60, { 99, 70, 40, 50, 99, 30, 0, 0 }, 5, 0, 7),
            op (2.3, 50, { 99, 75, 40, 50, 99, 20, 0, 0 }, 5, 0, 7),
            op (0.5, 56, { 99, 60, 40, 50, 99, 40, 0, 0 }, 5, 0, 7),
            op (1, 60, { 99, 85, 40, 50, 99, 10, 0, 0 }, 5, 0, 7) }),
            { 99, 60, 99, 99, 56, 50, 50, 50 }));

        // 27 CHOIR: soft "ooh" voices.
        v.push_back (voice ("CHOIR", 8, 4, {
            op (1, 99, { 40, 30, 20, 40, 99, 95, 92, 0 }, 1, 1, 6, 1),
            op (1, 60, { 40, 30, 20, 40, 99, 90, 85, 0 }, 2, 1, 8),
            op (1, 97, { 40, 30, 20, 40, 99, 95, 92, 0 }, 1, 1, 9, 1),
            op (2, 54, { 40, 30, 20, 40, 99, 90, 85, 0 }, 2, 1, 5),
            op (3, 48, { 40, 30, 20, 40, 99, 90, 85, 0 }, 2, 1, 7),
            op (5, 40, { 40, 30, 20, 40, 99, 90, 85, 0 }, 2, 1, 7) }, 32, 50, 8, 6, 4, 2));

        // 28 CHIME PAD: bell attack over a soft pad.
        v.push_back (voice ("CHIME PAD", 22, 3, {
            op (1, 96, pad, 1, 1, 6),
            op (1, 60, pad, 1, 1, 8),
            op (1, 92, pad, 1, 1, 9),
            op (4, 88, { 99, 40, 25, 45, 99, 60, 0, 0 }, 3, 2, 7),
            op (1, 90, pad, 1, 1, 5),
            op (3.5, 70, { 99, 40, 25, 45, 99, 60, 0, 0 }, 3, 2, 7) }, 30, 40, 6, 0, 4, 2));

        // 29 ICE BELLS: glassy, crystal-clear bells (Friiz7's signature).
        v.push_back (voice ("ICE BELLS", 5, 5, {
            op (1, 97, { 99, 30, 22, 40, 99, 70, 0, 0 }, 3, 2, 7),
            op (3.5, 80, { 99, 35, 25, 40, 99, 60, 0, 0 }, 4, 2, 7),
            op (2, 92, { 99, 28, 20, 40, 99, 70, 0, 0 }, 3, 2, 9),
            op (5.2, 74, { 99, 40, 25, 40, 99, 55, 0, 0 }, 4, 2, 7),
            op (4, 86, { 99, 32, 20, 40, 99, 65, 0, 0 }, 3, 2, 5),
            op (13, 66, { 99, 45, 25, 40, 99, 50, 0, 0 }, 4, 2, 7) }));

        // 30 FROST PAD: slow, airy pad with a slow shimmer.
        v.push_back (voice ("FROST PAD", 1, 6, {
            op (1, 99, { 30, 22, 20, 30, 99, 95, 92, 0 }, 0, 1, 5, 1),
            op (3, 62, { 25, 20, 20, 30, 92, 88, 85, 0 }, 1, 1, 7),
            op (1, 97, { 28, 22, 20, 30, 99, 95, 92, 0 }, 0, 1, 10, 1),
            op (2, 58, { 26, 20, 20, 30, 92, 88, 85, 0 }, 1, 1, 7),
            op (7, 48, { 26, 20, 20, 30, 92, 88, 85, 0 }, 1, 1, 7),
            op (1, 55, { 26, 20, 20, 30, 92, 88, 85, 0 }, 1, 1, 7) }, 22, 40, 6, 12, 0, 2));

        // 31 SYNTH BRASS: soft-attack synth brass, with a gentle filter-like swell.
        v.push_back (voice ("SYN BRASS", 18, 6, {
            op (1, 99, { 60, 50, 99, 60, 99, 92, 92, 0 }, 1, 2, 7),
            op (1, 80, { 50, 40, 99, 60, 99, 90, 85, 0 }, 3, 2, 9),
            op (1, 74, { 45, 40, 99, 60, 99, 85, 80, 0 }, 3, 2, 5),
            op (1, 70, { 50, 40, 99, 60, 99, 85, 80, 0 }, 3, 2, 7),
            op (2, 60, { 50, 40, 99, 60, 99, 85, 80, 0 }, 3, 2, 7),
            op (1, 62, { 50, 40, 99, 60, 99, 85, 80, 0 }, 3, 2, 7) }, 35, 30, 5, 0, 4, 3));

        // 32 STORM: noise-like wind made with heavy feedback and a slow pitch sweep.
        v.push_back (withPitchEg (voice ("STORM", 1, 7, {
            op (1, 99, { 30, 20, 30, 30, 99, 90, 80, 0 }, 0, 0, 7),
            op (7, 99, { 30, 20, 30, 30, 99, 90, 80, 0 }, 0, 0, 7),
            op (1, 90, { 30, 20, 30, 30, 99, 90, 80, 0 }, 0, 0, 7),
            op (11, 99, { 30, 20, 30, 30, 99, 90, 80, 0 }, 0, 0, 7),
            op (13, 99, { 30, 20, 30, 30, 99, 90, 80, 0 }, 0, 0, 7),
            op (17, 99, hold, 0, 0, 7) }, 15, 0, 20, 30, 5, 5),
            { 20, 20, 20, 20, 70, 40, 60, 45 }));

        return v;
    }
}

const std::vector<VoiceData>& internalVoices()
{
    static const std::vector<VoiceData> voices = make();
    return voices;
}
} // namespace friiz
