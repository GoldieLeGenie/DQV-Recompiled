#pragma once
#include <cstdint>

namespace pc::sequence {
// Player and track flags occupy separate bytes in the SDK records.
constexpr unsigned active = 1, prepared = 2, paused = 4;
constexpr unsigned noteWait = 2, muted = 4, tied = 8, finishWait = 16, portamento = 32, comparison = 64,
                   strongMask = 128;

inline void flag(std::uint8_t& flags, unsigned bit, bool on) {
    flags = static_cast<std::uint8_t>(on ? flags | bit : flags & ~bit);
}

// SSEQ commands. Values below 0x80 encode the note key directly.
namespace opcode {
inline constexpr unsigned rest = 0x80;
inline constexpr unsigned program = 0x81;
inline constexpr unsigned openTrack = 0x93;
inline constexpr unsigned jump = 0x94;
inline constexpr unsigned call = 0x95;
inline constexpr unsigned randomArgument = 0xa0;
inline constexpr unsigned variableArgument = 0xa1;
inline constexpr unsigned conditional = 0xa2;
inline constexpr unsigned assign = 0xb0;
inline constexpr unsigned add = 0xb1;
inline constexpr unsigned subtract = 0xb2;
inline constexpr unsigned multiply = 0xb3;
inline constexpr unsigned divide = 0xb4;
inline constexpr unsigned shift = 0xb5;
inline constexpr unsigned randomize = 0xb6;
inline constexpr unsigned equal = 0xb8;
inline constexpr unsigned greaterEqual = 0xb9;
inline constexpr unsigned greater = 0xba;
inline constexpr unsigned lessEqual = 0xbb;
inline constexpr unsigned less = 0xbc;
inline constexpr unsigned notEqual = 0xbd;
inline constexpr unsigned pan = 0xc0;
inline constexpr unsigned trackVolume = 0xc1;
inline constexpr unsigned playerVolume = 0xc2;
inline constexpr unsigned transpose = 0xc3;
inline constexpr unsigned bend = 0xc4;
inline constexpr unsigned bendRange = 0xc5;
inline constexpr unsigned priority = 0xc6;
inline constexpr unsigned noteWait = 0xc7;
inline constexpr unsigned tie = 0xc8;
inline constexpr unsigned portamentoKey = 0xc9;
inline constexpr unsigned modulationDepth = 0xca;
inline constexpr unsigned modulationSpeed = 0xcb;
inline constexpr unsigned modulationTarget = 0xcc;
inline constexpr unsigned modulationRange = 0xcd;
inline constexpr unsigned portamento = 0xce;
inline constexpr unsigned portamentoTime = 0xcf;
inline constexpr unsigned attack = 0xd0;
inline constexpr unsigned decay = 0xd1;
inline constexpr unsigned sustain = 0xd2;
inline constexpr unsigned release = 0xd3;
inline constexpr unsigned loopStart = 0xd4;
inline constexpr unsigned expression = 0xd5;
inline constexpr unsigned printVariable = 0xd6;
inline constexpr unsigned mute = 0xd7;
inline constexpr unsigned modulationDelay = 0xe0;
inline constexpr unsigned tempo = 0xe1;
inline constexpr unsigned sweep = 0xe3;
inline constexpr unsigned loopEnd = 0xfc;
inline constexpr unsigned returnFromCall = 0xfd;
inline constexpr unsigned allocateTracks = 0xfe;
inline constexpr unsigned endTrack = 0xff;
} // namespace opcode
} // namespace pc::sequence
