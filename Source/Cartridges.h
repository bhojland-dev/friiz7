#pragma once
#include <array>
#include <cstdint>
#include <string>
#include "Sysex.h"

namespace friiz
{
// The ROM cartridges that come with Friiz7: 32 voices each, in the original's cartridge format.
struct RomCartridge
{
    std::string label;      // printed on the cartridge, e.g. "ROM 1"
    std::string title;      // e.g. "KEYS & MALLETS"
    uint32_t colour;        // label stripe, 0xAARRGGBB
    sysex::Bank voices;
};

constexpr int numRomCartridges = 4;
const std::array<RomCartridge, numRomCartridges>& romCartridges();
}
