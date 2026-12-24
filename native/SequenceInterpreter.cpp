#include "SoundSequence.hpp"
#include "SequenceCommands.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace pc {
using namespace sequence;

int SoundSequence::readOperand(Track& track, Player& player, Operand type) {
    if (type == Operand::byte) {
        return read(track);
    }
    if (type == Operand::word) {
        return read(track, 2);
    }
    if (type == Operand::variableLength) {
        unsigned result = 0;
        for (unsigned i = 0; i < 5; ++i) {
            const auto b = read(track);
            if (result > 0xffffff) {
                throw std::runtime_error("Sequence variable-length value overflow");
            }
            result = (result << 7) | (b & 127);
            if (!(b & 128)) {
                return static_cast<int>(result);
            }
        }
        throw std::runtime_error("Unterminated sequence variable-length value");
    }
    if (type == Operand::randomRange) {
        const int low = static_cast<std::int16_t>(read(track, 2)),
                  high = static_cast<std::int16_t>(read(track, 2));
        return low + static_cast<int>((std::int64_t(random()) * (high - low + 1)) >> 16);
    }
    if (type == Operand::variable) {
        return *variable(player, read(track));
    }
    throw std::runtime_error("Invalid sequence value type");
}

bool SoundSequence::advanceTrackVoices(Track& track) {
    const int owner = static_cast<int>(&track - tracks_.data());
    bool hasVoice = false;
    for (auto& voice : voices_.voices) {
        if (voice.owner == owner) {
            hasVoice = true;
            if (voice.length > 0) {
                --voice.length;
            }
            if (!voice.autoSweep && voice.sweepCounter < voice.sweepLength) {
                ++voice.sweepCounter;
            }
        }
    }

    return hasVoice;
}

void SoundSequence::executeVariable(Track& track, Player& player, unsigned command, unsigned index,
                                    std::int16_t operand) {
    auto* var = variable(player, index);
    int current = *var;
    switch (command) {
        case opcode::assign:
            current = operand;
            break;
        case opcode::add:
            current += operand;
            break;
        case opcode::subtract:
            current -= operand;
            break;
        case opcode::multiply:
            current *= operand;
            break;
        case opcode::divide:
            if (operand) {
                current /= operand;
            }
            break;
        case opcode::shift:
            if (operand >= 0) {
                current = operand >= 32
                              ? 0
                              : static_cast<std::int32_t>(static_cast<std::uint32_t>(current) << operand);
            } else {
                current = -int(operand) >= 32 ? (current < 0 ? -1 : 0) : current >> -int(operand);
            }
            break;
        case opcode::randomize:
            current = static_cast<int>((random() * (unsigned(std::abs(int(operand))) + 1)) >> 16);
            if (operand < 0) {
                current = -current;
            }
            break;
        case opcode::equal:
            flag(track.p.flags, comparison, current == operand);
            break;
        case opcode::greaterEqual:
            flag(track.p.flags, comparison, current >= operand);
            break;
        case opcode::greater:
            flag(track.p.flags, comparison, current > operand);
            break;
        case opcode::lessEqual:
            flag(track.p.flags, comparison, current <= operand);
            break;
        case opcode::less:
            flag(track.p.flags, comparison, current < operand);
            break;
        case opcode::notEqual:
            flag(track.p.flags, comparison, current != operand);
            break;
    }
    if (command < opcode::equal) {
        *var = static_cast<std::int16_t>(current);
    }
}

void SoundSequence::setTrackParameter(Track& track, Player& player, unsigned command, std::uint8_t operand) {
    switch (command) {
        case opcode::pan:
            track.p.pan = static_cast<std::int8_t>(operand - 64);
            break;
        case opcode::trackVolume:
            track.p.volume = operand;
            break;
        case opcode::playerVolume:
            player.p.volume = operand;
            break;
        case opcode::transpose:
            track.p.transpose = static_cast<std::int8_t>(operand);
            break;
        case opcode::bend:
            track.p.bend = static_cast<std::int8_t>(operand);
            break;
        case opcode::bendRange:
            track.p.bendRange = operand;
            break;
        case opcode::priority:
            track.p.priority = operand;
            break;
        case opcode::noteWait:
            flag(track.p.flags, noteWait, operand & 1);
            break;
        case opcode::tie:
            flag(track.p.flags, tied, operand & 1);
            release(track, player, -1, true);
            break;
        case opcode::portamentoKey:
            track.p.portamentoKey = static_cast<std::uint8_t>(operand + track.p.transpose);
            track.p.flags |= portamento;
            break;
        case opcode::modulationDepth:
            track.p.modulation.depth = operand;
            break;
        case opcode::modulationSpeed:
            track.p.modulation.speed = operand;
            break;
        case opcode::modulationTarget:
            track.p.modulation.target = operand;
            break;
        case opcode::modulationRange:
            track.p.modulation.range = operand;
            break;
        case opcode::portamento:
            flag(track.p.flags, portamento, operand & 1);
            break;
        case opcode::portamentoTime:
            track.p.portamentoTime = operand;
            break;
        case opcode::attack:
            track.p.attack = operand;
            break;
        case opcode::decay:
            track.p.decay = operand;
            break;
        case opcode::sustain:
            track.p.sustain = operand;
            break;
        case opcode::release:
            track.p.release = operand;
            break;
        case opcode::loopStart:
            if (track.depth < track.returns.size()) {
                track.returns[track.depth] = track.cursor;
                track.loops[track.depth++] = operand;
            }
            break;
        case opcode::expression:
            track.p.expression = operand;
            break;
        case opcode::printVariable:
            break; // Print-variable is disabled by the retail driver.
        case opcode::mute:
            mute(track, player, operand);
            break;
    }
}

bool SoundSequence::step(Track& track, Player& player, bool playNotes) {
    const bool hasVoice = advanceTrackVoices(track);
    if (track.p.flags & finishWait) {
        if (hasVoice) {
            return true;
        }
        track.p.flags &= ~finishWait;
    }
    if (track.wait > 0 && --track.wait > 0) {
        return true;
    }
    unsigned instructions = 0;
    while (!track.wait && !(track.p.flags & finishWait)) {
        if (++instructions > 100000) {
            throw std::runtime_error("Sequence loops without advancing musical time");
        }
        // A skipped conditional still consumes all operands, including random draws.
        unsigned command = read(track);
        Operand special = Operand::normal;
        bool run = true;
        if (command == opcode::conditional) {
            command = read(track);
            run = (track.p.flags & comparison) != 0;
        }
        if (command == opcode::randomArgument) {
            command = read(track);
            special = Operand::randomRange;
        }
        if (command == opcode::variableArgument) {
            command = read(track);
            special = Operand::variable;
        }
        auto argument = [&](Operand type) {
            return readOperand(track, player, special == Operand::normal ? type : special);
        };
        if (command < opcode::rest) {
            const auto velocity = read(track);
            const int length = argument(Operand::variableLength);
            if (!run) {
                continue;
            }
            const int key = std::clamp(int(command) + track.p.transpose, 0, 127);
            if (!(track.p.flags & muted) && playNotes) {
                note(track, player, key, velocity, length > 0 ? length : -1);
            }
            track.p.portamentoKey = static_cast<std::uint8_t>(key);
            if (track.p.flags & noteWait) {
                track.wait = length;
                if (!length) {
                    track.p.flags |= finishWait;
                }
            }
            continue;
        }
        if (command == opcode::rest || command == opcode::program) {
            const int operand = argument(Operand::variableLength);
            if (run) {
                if (command == opcode::rest) {
                    track.wait = operand;
                } else if (operand < 65536) {
                    track.p.program = static_cast<std::uint16_t>(operand);
                }
            }
            continue;
        }
        if (command == opcode::openTrack) {
            const unsigned index = read(track), offset = read(track, 3);
            if (run) {
                if (auto* next = this->track(player, index); next && next != &track) {
                    release(*next, player, -1, true);
                    next->data = track.data;
                    seek(*next, offset);
                }
            }
            continue;
        }
        if (command == opcode::jump || command == opcode::call) {
            const unsigned offset = read(track, 3);
            if (run) {
                if (command == opcode::jump) {
                    seek(track, offset);
                } else if (track.depth < track.returns.size()) {
                    track.returns[track.depth++] = track.cursor;
                    seek(track, offset);
                }
            }
            continue;
        }
        if (command >= opcode::assign && command <= opcode::notEqual) {
            const auto index = read(track);
            const auto operand = static_cast<std::int16_t>(argument(Operand::word));
            if (!run) {
                continue;
            }
            executeVariable(track, player, command, index, operand);
            continue;
        }
        if (command >= opcode::pan && command <= opcode::mute) {
            const auto operand = static_cast<std::uint8_t>(argument(Operand::byte));
            if (!run) {
                continue;
            }
            setTrackParameter(track, player, command, operand);
            continue;
        }
        if (command == opcode::modulationDelay || command == opcode::tempo || command == opcode::sweep) {
            const auto operand = static_cast<std::uint16_t>(argument(Operand::word));
            if (run) {
                if (command == opcode::modulationDelay) {
                    track.p.modulation.delay = operand;
                } else if (command == opcode::tempo) {
                    player.p.tempo = operand;
                } else {
                    track.p.sweep = static_cast<std::int16_t>(operand);
                }
            }
            continue;
        }
        if (command == opcode::loopEnd) {
            if (run && track.depth) {
                auto& remaining = track.loops[track.depth - 1];
                if (remaining && --remaining == 0) {
                    --track.depth;
                } else {
                    seek(track, track.returns[track.depth - 1]);
                }
            }
            continue;
        }
        if (command == opcode::returnFromCall) {
            if (run && track.depth) {
                seek(track, track.returns[--track.depth]);
            }
            continue;
        }
        if (command == opcode::allocateTracks) {
            continue;
        }
        if (command == opcode::endTrack) {
            if (run) {
                return false;
            }
            continue;
        }
        throw std::runtime_error("Unknown sequence opcode: " + std::to_string(command));
    }
    return true;
}

} // namespace pc
