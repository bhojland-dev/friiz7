#pragma once
#include <array>
#include <cmath>
#include "VoiceData.h"

// Helpers for programming voices in code (internal voices and cartridges).
// Rates and levels mean what they mean on the original (see FmEngine.h): for example a decay
// rate of 25 falls about 4 dB per second, 40 about 20 dB/s and 60 about 190 dB/s, and a
// full-level modulator (99) bends the phase by +-2 cycles.
// Operators are listed OP1..OP6. Envelopes: R1 R2 R3 R4, L1 L2 L3 L4.
namespace friiz::build
{
    struct Eg { int r1, r2, r3, r4, l1, l2, l3, l4; };

    inline OperatorData op (double ratio, int level, Eg e, int vel = 2, int rateScale = 2, int detune = 7,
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

    inline OperatorData fixedOp (int range, int fine, int level, Eg e, int vel = 2)
    {
        auto o = op (1.0, level, e, vel, 0);
        o.fixedFrequency = 1;
        o.coarse = (uint8_t) range;   // 0 = 1 Hz, 1 = 10 Hz, 2 = 100 Hz, 3 = 1 kHz
        o.fine = (uint8_t) fine;
        return o;
    }

    // Keyboard level scaling: quieter towards the right (typical for bright modulators).
    inline OperatorData scaled (OperatorData o, int bp, int leftDepth, int rightDepth, int lc = 0, int rc = 0)
    {
        o.breakPoint = (uint8_t) bp; o.leftDepth = (uint8_t) leftDepth; o.rightDepth = (uint8_t) rightDepth;
        o.leftCurve = (uint8_t) lc; o.rightCurve = (uint8_t) rc;
        return o;
    }

    inline VoiceData voice (const char* name, int algorithm, int feedback, std::array<OperatorData, 6> ops,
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

    inline VoiceData withPitchEg (VoiceData v, Eg e)
    {
        v.pitchRate = { (uint8_t) e.r1, (uint8_t) e.r2, (uint8_t) e.r3, (uint8_t) e.r4 };
        v.pitchLevel = { (uint8_t) e.l1, (uint8_t) e.l2, (uint8_t) e.l3, (uint8_t) e.l4 };
        return v;
    }

    // Common envelopes.
    constexpr Eg organ   { 99, 80, 99, 75,  99, 99, 99, 0 };
    constexpr Eg pad     { 45, 30, 20, 48,  99, 95, 92, 0 };
    constexpr Eg slowPad { 30, 22, 20, 46,  99, 95, 92, 0 };

}
