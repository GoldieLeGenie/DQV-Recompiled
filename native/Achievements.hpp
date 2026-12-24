#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

// The PC version's achievements (RetroAchievements' set), earned in the game
// itself and kept in saves\achievements.ini for every adventure log.
namespace pc {
struct AchievementText {
    const char* title = nullptr;
    const char* description = nullptr;
};

struct Achievement {
    int id; // RetroAchievements' number, also the badge's file name
    AchievementText english, french, german, italian, spanish;
};

// Every achievement, in the order of the menu (native/AchievementList.cpp).
std::span<const Achievement> achievementList();

int achievementCount();
int achievementIndex(int id); // -1 when unknown
bool achievementUnlocked(int index);
void unlockAchievement(int index);
int achievementsUnlocked();
// Steps of an achievement earned in several parts, one bit each.
unsigned achievementProgress(int index);
void addAchievementProgress(int index, unsigned bits);
void loadAchievements();
// The next unlocked achievement to announce, -1 when there is none.
int takeAchievementToast();

// Reads a picture of the resources: straight ARGB, empty when missing.
using PictureReader = std::function<std::vector<std::uint32_t>(const std::string& name, int& width, int& height)>;
void setPictureReader(PictureReader reader);
// The badge, hdCellSize x hdCellSize; a medal when the resources have none.
std::shared_ptr<const std::vector<std::uint32_t>> achievementBadge(int index, bool locked);

// Texts in a game language (0..5, as GameSettings::language).
const char* achievementTitle(int index, int language);
const char* achievementDescription(int index, int language);
const char* achievementsTitle(int language); // menu entries
const char* achievementsUnlockedPage(int language);
const char* achievementsLockedPage(int language);
const char* achievementUnlockedBanner(int language);
const char* achievementsNone(int language);
} // namespace pc
