#include "Sysex.h"
#include <algorithm>

namespace friiz::sysex
{
namespace
{
    uint8_t clampTo (int value, int max) { return (uint8_t) std::clamp (value, 0, max); }

    char nameChar (uint8_t c)
    {
        c &= 0x7f;
        if (c == 126) return '>';   // shown as arrows on the original's display
        if (c == 127) return '<';
        return c < 32 ? ' ' : (char) c;
    }
}

void packVoice (const VoiceData& v, uint8_t* d)
{
    std::fill (d, d + packedVoiceSize, (uint8_t) 0);
    for (int n = 0; n < 6; ++n)
    {
        const auto& o = v.op[(size_t) (5 - n)];   // OP6 first
        uint8_t* p = d + n * 17;
        for (int i = 0; i < 4; ++i) { p[i] = clampTo (o.rate[(size_t) i], 99); p[4 + i] = clampTo (o.level[(size_t) i], 99); }
        p[8] = clampTo (o.breakPoint, 99);
        p[9] = clampTo (o.leftDepth, 99);
        p[10] = clampTo (o.rightDepth, 99);
        p[11] = (uint8_t) ((clampTo (o.rightCurve, 3) << 2) | clampTo (o.leftCurve, 3));
        p[12] = (uint8_t) ((clampTo (o.detune, 14) << 3) | clampTo (o.rateScaling, 7));
        p[13] = (uint8_t) ((clampTo (o.velocitySens, 7) << 2) | clampTo (o.ampModSens, 3));
        p[14] = clampTo (o.outputLevel, 99);
        p[15] = (uint8_t) ((clampTo (o.coarse, 31) << 1) | (o.fixedFrequency ? 1 : 0));
        p[16] = clampTo (o.fine, 99);
    }
    for (int i = 0; i < 4; ++i) { d[102 + i] = clampTo (v.pitchRate[(size_t) i], 99); d[106 + i] = clampTo (v.pitchLevel[(size_t) i], 99); }
    d[110] = clampTo (v.algorithm, 31);
    d[111] = (uint8_t) ((v.oscKeySync ? 8 : 0) | clampTo (v.feedback, 7));
    d[112] = clampTo (v.lfoSpeed, 99);
    d[113] = clampTo (v.lfoDelay, 99);
    d[114] = clampTo (v.lfoPitchDepth, 99);
    d[115] = clampTo (v.lfoAmpDepth, 99);
    d[116] = (uint8_t) ((clampTo (v.pitchModSens, 7) << 4) | (clampTo (v.lfoWave, 5) << 1) | (v.lfoKeySync ? 1 : 0));
    d[117] = clampTo (v.transpose, 48);
    for (size_t i = 0; i < 10; ++i)
        d[118 + i] = (uint8_t) (i < v.name.size() ? (v.name[i] & 0x7f) : ' ');
}

VoiceData unpackVoice (const uint8_t* d)
{
    VoiceData v;
    for (int n = 0; n < 6; ++n)
    {
        auto& o = v.op[(size_t) (5 - n)];
        const uint8_t* p = d + n * 17;
        for (int i = 0; i < 4; ++i) { o.rate[(size_t) i] = clampTo (p[i] & 0x7f, 99); o.level[(size_t) i] = clampTo (p[4 + i] & 0x7f, 99); }
        o.breakPoint = clampTo (p[8] & 0x7f, 99);
        o.leftDepth = clampTo (p[9] & 0x7f, 99);
        o.rightDepth = clampTo (p[10] & 0x7f, 99);
        o.leftCurve = (uint8_t) (p[11] & 3);
        o.rightCurve = (uint8_t) ((p[11] >> 2) & 3);
        o.rateScaling = (uint8_t) (p[12] & 7);
        o.detune = clampTo ((p[12] >> 3) & 15, 14);
        o.ampModSens = (uint8_t) (p[13] & 3);
        o.velocitySens = (uint8_t) ((p[13] >> 2) & 7);
        o.outputLevel = clampTo (p[14] & 0x7f, 99);
        o.fixedFrequency = (uint8_t) (p[15] & 1);
        o.coarse = (uint8_t) ((p[15] >> 1) & 31);
        o.fine = clampTo (p[16] & 0x7f, 99);
    }
    for (int i = 0; i < 4; ++i) { v.pitchRate[(size_t) i] = clampTo (d[102 + i] & 0x7f, 99); v.pitchLevel[(size_t) i] = clampTo (d[106 + i] & 0x7f, 99); }
    v.algorithm = (uint8_t) (d[110] & 31);
    v.feedback = (uint8_t) (d[111] & 7);
    v.oscKeySync = (uint8_t) ((d[111] >> 3) & 1);
    v.lfoSpeed = clampTo (d[112] & 0x7f, 99);
    v.lfoDelay = clampTo (d[113] & 0x7f, 99);
    v.lfoPitchDepth = clampTo (d[114] & 0x7f, 99);
    v.lfoAmpDepth = clampTo (d[115] & 0x7f, 99);
    v.lfoKeySync = (uint8_t) (d[116] & 1);
    v.lfoWave = clampTo ((d[116] >> 1) & 7, 5);
    v.pitchModSens = (uint8_t) ((d[116] >> 4) & 7);
    v.transpose = clampTo (d[117] & 0x7f, 48);
    v.name.clear();
    for (int i = 0; i < 10; ++i) v.name += nameChar (d[118 + i]);
    while (! v.name.empty() && v.name.back() == ' ') v.name.pop_back();
    return v;
}

std::vector<uint8_t> packBank (const Bank& bank)
{
    std::vector<uint8_t> data (bankDataSize);
    for (size_t i = 0; i < 32; ++i) packVoice (bank[i], data.data() + i * packedVoiceSize);
    return data;
}

std::vector<uint8_t> makeBankMessage (const Bank& bank)
{
    const auto data = packBank (bank);
    std::vector<uint8_t> m { 0xf0, 0x43, 0x00, 0x09, 0x20, 0x00 };
    int sum = 0;
    for (auto b : data) { m.push_back (b); sum += b; }
    m.push_back ((uint8_t) ((128 - (sum & 127)) & 127));
    m.push_back (0xf7);
    return m;
}

bool readBank (const uint8_t* data, size_t size, Bank& out, std::string& error)
{
    const uint8_t* voices = nullptr;
    for (size_t i = 0; i + bankMessageSize - 2 <= size && voices == nullptr; ++i)
        if (data[i] == 0xf0 && data[i + 1] == 0x43 && (data[i + 2] & 0xf0) == 0x00
            && data[i + 3] == 0x09 && data[i + 4] == 0x20 && data[i + 5] == 0x00)
            voices = data + i + 6;
    if (voices == nullptr && size == bankDataSize)
        voices = data;
    if (voices == nullptr)
    {
        error = size > 0 && data[0] == 0xf0 ? "NOT A 32 VOICE BANK" : "NOT A SYX BANK";
        return false;
    }
    for (size_t i = 0; i < 32; ++i) out[i] = unpackVoice (voices + i * packedVoiceSize);
    return true;
}
}
