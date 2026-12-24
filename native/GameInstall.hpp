#pragma once
#include <filesystem>
#include <string>
#include <functional>
#include <map>
#include <vector>
#include <cstdint>

namespace pc {
// The game's data comes from the player's own copies of the game, extracted
// into the assets folder when the game is built (build.ps1, dqv_pack): the
// European Nintendo DS ROM (required) and the Android version's data file
// (.obb, optional HD sound).

// The ROM's four-letter game code ("YV5P" for the European Dragon Quest V),
// empty when the file is not a Nintendo DS ROM.
std::string romGameCode(const std::filesystem::path& rom);
inline constexpr const char* europeanGameCode = "YV5P";
// Read resources on demand without materializing thousands of temporary files.
using InstallFiles = std::map<std::string, std::function<std::vector<std::uint8_t>()>>;
void indexRom(const std::filesystem::path& rom, InstallFiles& files);
void indexInstalledGame(const std::filesystem::path& path, InstallFiles& files);
void indexMobileSounds(const std::filesystem::path& obb, InstallFiles& files);
// Copies the ROM's file system (data/...) into a folder; throws on another ROM.
void extractRom(const std::filesystem::path& rom, const std::filesystem::path& folder);
// Copies the Android version's sounds (assets/sound in the .obb, or its AKB
// files wherever they are) into folder/data/SOUND/MOBILE and returns how many
// recordings it found; throws when the file has none.
std::size_t extractMobileSounds(const std::filesystem::path& obb, const std::filesystem::path& folder);
} // namespace pc
