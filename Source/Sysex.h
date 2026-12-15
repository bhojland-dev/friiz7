#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "VoiceData.h"

// Classic six-operator voice banks in the standard system-exclusive format: 32 voices of
// 128 packed bytes each ("VMEM"), as stored on the original's cartridges and shared as .syx
// files. Operators are stored OP6 first, as on the original.
namespace friiz::sysex
{
using Bank = std::array<VoiceData, 32>;

constexpr size_t packedVoiceSize = 128;
constexpr size_t bankDataSize = 32 * packedVoiceSize;    // 4096
constexpr size_t bankMessageSize = 6 + bankDataSize + 2; // F0 43 0n 09 20 00, data, checksum, F7

void packVoice (const VoiceData& v, uint8_t* dest);      // writes 128 bytes
VoiceData unpackVoice (const uint8_t* src);              // reads 128 bytes; out-of-range values are clamped

// A complete bank message (F0 ... F7) with the checksum, ready to save as a .syx file.
std::vector<uint8_t> makeBankMessage (const Bank& bank);
// The 4096 data bytes alone.
std::vector<uint8_t> packBank (const Bank& bank);

// Reads a bank from a .syx file's bytes. Accepts a bank message anywhere in the data (the
// checksum is not required to match, as many shared files have small errors) or 4096 bytes of
// bare voice data. Returns false and sets error if no bank is found.
bool readBank (const uint8_t* data, size_t size, Bank& out, std::string& error);
}
