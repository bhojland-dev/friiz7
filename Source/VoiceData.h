#pragma once
#include <array>
#include <cstdint>
#include <string>

// One Friiz7 voice: the same parameters, ranges and meanings as a classic six-operator
// FM voice (the 155 values of one voice in a 1983-style synth). Operators are numbered
// 1..6 as printed on the panel and stored as op[0]..op[5].
namespace friiz
{
struct OperatorData
{
    std::array<uint8_t, 4> rate { 99, 99, 99, 99 };   // EG rates R1..R4, 0..99
    std::array<uint8_t, 4> level { 99, 99, 99, 0 };   // EG levels L1..L4, 0..99
    uint8_t breakPoint = 39;     // 0..99, 39 = C3 (MIDI 60)
    uint8_t leftDepth = 0;       // keyboard level scaling, 0..99
    uint8_t rightDepth = 0;
    uint8_t leftCurve = 0;       // 0 = -LIN, 1 = -EXP, 2 = +EXP, 3 = +LIN
    uint8_t rightCurve = 0;
    uint8_t rateScaling = 0;     // 0..7
    uint8_t ampModSens = 0;      // 0..3
    uint8_t velocitySens = 0;    // 0..7
    uint8_t outputLevel = 0;     // 0..99
    uint8_t fixedFrequency = 0;  // 0 = ratio, 1 = fixed
    uint8_t coarse = 1;          // 0..31
    uint8_t fine = 0;            // 0..99
    uint8_t detune = 7;          // 0..14, 7 = centre
};

struct VoiceData
{
    std::array<OperatorData, 6> op {};
    std::array<uint8_t, 4> pitchRate { 99, 99, 99, 99 };
    std::array<uint8_t, 4> pitchLevel { 50, 50, 50, 50 };   // 50 = no pitch change
    uint8_t algorithm = 0;       // 0..31 (shown as 1..32)
    uint8_t feedback = 0;        // 0..7
    uint8_t oscKeySync = 1;      // 1 = oscillators restart on each key
    uint8_t lfoSpeed = 35;       // 0..99
    uint8_t lfoDelay = 0;
    uint8_t lfoPitchDepth = 0;   // PMD
    uint8_t lfoAmpDepth = 0;     // AMD
    uint8_t lfoKeySync = 1;
    uint8_t lfoWave = 0;         // 0 tri, 1 saw down, 2 saw up, 3 square, 4 sine, 5 sample & hold
    uint8_t pitchModSens = 3;    // 0..7
    uint8_t transpose = 24;      // 0..48, 24 = C3
    std::string name = "INIT VOICE";
};

// The 32 algorithms. For each operator (index 0 = OP1): a bit mask of the operators that
// modulate it, whether it is a carrier, and which operator's output is fed back into which.
// Modulators always have higher numbers than what they modulate, so the operators can be
// computed from OP6 down to OP1 in one pass.
struct Algorithm
{
    std::array<uint8_t, 6> modulators;   // bit n = OP(n+1) modulates this operator
    uint8_t carriers;                    // bit n = OP(n+1) goes to the output
    uint8_t feedbackFrom;                // operator index whose output is fed back
    uint8_t feedbackTo;                  // operator index that receives it
};

constexpr uint8_t OP (int n) { return (uint8_t) (1u << (n - 1)); }

inline const std::array<Algorithm, 32>& algorithms()
{
    //                         OP1 mods          OP2      OP3                    OP4               OP5     OP6   carriers                    fb from,to
    static const std::array<Algorithm, 32> table { {
        /* 1 */ { { OP(2), 0, OP(4), OP(5), OP(6), 0 },                   (uint8_t) (OP(1) | OP(3)),                         5, 5 },
        /* 2 */ { { OP(2), 0, OP(4), OP(5), OP(6), 0 },                   (uint8_t) (OP(1) | OP(3)),                         1, 1 },
        /* 3 */ { { OP(2), OP(3), 0, OP(5), OP(6), 0 },                   (uint8_t) (OP(1) | OP(4)),                         5, 5 },
        /* 4 */ { { OP(2), OP(3), 0, OP(5), OP(6), 0 },                   (uint8_t) (OP(1) | OP(4)),                         3, 5 },
        /* 5 */ { { OP(2), 0, OP(4), 0, OP(6), 0 },                       (uint8_t) (OP(1) | OP(3) | OP(5)),                 5, 5 },
        /* 6 */ { { OP(2), 0, OP(4), 0, OP(6), 0 },                       (uint8_t) (OP(1) | OP(3) | OP(5)),                 4, 5 },
        /* 7 */ { { OP(2), 0, (uint8_t) (OP(4) | OP(5)), 0, OP(6), 0 },   (uint8_t) (OP(1) | OP(3)),                         5, 5 },
        /* 8 */ { { OP(2), 0, (uint8_t) (OP(4) | OP(5)), 0, OP(6), 0 },   (uint8_t) (OP(1) | OP(3)),                         3, 3 },
        /* 9 */ { { OP(2), 0, (uint8_t) (OP(4) | OP(5)), 0, OP(6), 0 },   (uint8_t) (OP(1) | OP(3)),                         1, 1 },
        /*10 */ { { OP(2), OP(3), 0, (uint8_t) (OP(5) | OP(6)), 0, 0 },   (uint8_t) (OP(1) | OP(4)),                         2, 2 },
        /*11 */ { { OP(2), OP(3), 0, (uint8_t) (OP(5) | OP(6)), 0, 0 },   (uint8_t) (OP(1) | OP(4)),                         5, 5 },
        /*12 */ { { OP(2), 0, (uint8_t) (OP(4) | OP(5) | OP(6)), 0, 0, 0 }, (uint8_t) (OP(1) | OP(3)),                       1, 1 },
        /*13 */ { { OP(2), 0, (uint8_t) (OP(4) | OP(5) | OP(6)), 0, 0, 0 }, (uint8_t) (OP(1) | OP(3)),                       5, 5 },
        /*14 */ { { OP(2), 0, OP(4), (uint8_t) (OP(5) | OP(6)), 0, 0 },   (uint8_t) (OP(1) | OP(3)),                         5, 5 },
        /*15 */ { { OP(2), 0, OP(4), (uint8_t) (OP(5) | OP(6)), 0, 0 },   (uint8_t) (OP(1) | OP(3)),                         1, 1 },
        /*16 */ { { (uint8_t) (OP(2) | OP(3) | OP(5)), 0, OP(4), 0, OP(6), 0 }, OP(1),                                       5, 5 },
        /*17 */ { { (uint8_t) (OP(2) | OP(3) | OP(5)), 0, OP(4), 0, OP(6), 0 }, OP(1),                                       1, 1 },
        /*18 */ { { (uint8_t) (OP(2) | OP(3) | OP(4)), 0, 0, OP(5), OP(6), 0 }, OP(1),                                       2, 2 },
        /*19 */ { { OP(2), OP(3), 0, OP(6), OP(6), 0 },                   (uint8_t) (OP(1) | OP(4) | OP(5)),                 5, 5 },
        /*20 */ { { OP(3), OP(3), 0, (uint8_t) (OP(5) | OP(6)), 0, 0 },   (uint8_t) (OP(1) | OP(2) | OP(4)),                 2, 2 },
        /*21 */ { { OP(3), OP(3), 0, OP(6), OP(6), 0 },                   (uint8_t) (OP(1) | OP(2) | OP(4) | OP(5)),         2, 2 },
        /*22 */ { { OP(2), 0, OP(6), OP(6), OP(6), 0 },                   (uint8_t) (OP(1) | OP(3) | OP(4) | OP(5)),         5, 5 },
        /*23 */ { { 0, OP(3), 0, OP(6), OP(6), 0 },                       (uint8_t) (OP(1) | OP(2) | OP(4) | OP(5)),         5, 5 },
        /*24 */ { { 0, 0, OP(6), OP(6), OP(6), 0 },                       (uint8_t) (OP(1) | OP(2) | OP(3) | OP(4) | OP(5)), 5, 5 },
        /*25 */ { { 0, 0, 0, OP(6), OP(6), 0 },                           (uint8_t) (OP(1) | OP(2) | OP(3) | OP(4) | OP(5)), 5, 5 },
        /*26 */ { { 0, OP(3), 0, (uint8_t) (OP(5) | OP(6)), 0, 0 },       (uint8_t) (OP(1) | OP(2) | OP(4)),                 5, 5 },
        /*27 */ { { 0, OP(3), 0, (uint8_t) (OP(5) | OP(6)), 0, 0 },       (uint8_t) (OP(1) | OP(2) | OP(4)),                 2, 2 },
        /*28 */ { { OP(2), 0, OP(4), OP(5), 0, 0 },                       (uint8_t) (OP(1) | OP(3) | OP(6)),                 4, 4 },
        /*29 */ { { 0, 0, OP(4), 0, OP(6), 0 },                           (uint8_t) (OP(1) | OP(2) | OP(3) | OP(5)),         5, 5 },
        /*30 */ { { 0, 0, OP(4), OP(5), 0, 0 },                           (uint8_t) (OP(1) | OP(2) | OP(3) | OP(6)),         4, 4 },
        /*31 */ { { 0, 0, 0, 0, OP(6), 0 },                               (uint8_t) (OP(1) | OP(2) | OP(3) | OP(4) | OP(5)), 5, 5 },
        /*32 */ { { 0, 0, 0, 0, 0, 0 },                                   (uint8_t) 0x3f,                                    5, 5 },
    } };
    return table;
}
} // namespace friiz
