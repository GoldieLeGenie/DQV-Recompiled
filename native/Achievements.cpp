#include "Achievements.hpp"
#include "HdPictures.hpp"
#include "SaveStore.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace pc {
namespace {
struct State {
    std::time_t unlocked = 0;
    unsigned progress = 0;
};

std::vector<State>& states() {
    static std::vector<State> s(achievementList().size());
    return s;
}

std::deque<int> toasts;
bool loaded = false;
PictureReader pictureReader;

bool known(int index) {
    return index >= 0 && index < achievementCount();
}

std::filesystem::path achievementsFile() {
    return saveDirectory() / "achievements.ini";
}

void saveAchievements() {
    if (!loaded) {
        return;
    }
    const auto path = achievementsFile();
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::trunc);
    for (int i = 0; i < achievementCount(); ++i) {
        const auto& state = states()[i];
        const int id = achievementList()[i].id;
        if (state.unlocked) {
            file << id << '=' << static_cast<long long>(state.unlocked) << '\n';
        } else if (state.progress) {
            file << "progress" << id << '=' << state.progress << '\n';
        }
    }
}

const char* pick(int language, const char* ja, const char* en, const char* fr, const char* de, const char* it,
                 const char* es) {
    const char* const texts[] = {ja, en, fr, de, it, es};
    return texts[language >= 0 && language < 6 ? language : 1];
}

const AchievementText& text(int index, int language) {
    const auto& a = achievementList()[index];
    const AchievementText* const texts[] = {&a.english, &a.english, &a.french, &a.german, &a.italian, &a.spanish};
    const auto& chosen = *texts[language >= 0 && language < 6 ? language : 1];
    return chosen.title ? chosen : a.english;
}

// The picture resized to `size` x `size` (bilinear, straight ARGB).
std::vector<std::uint32_t> scaled(const std::vector<std::uint32_t>& source, int width, int height, int size) {
    std::vector<std::uint32_t> result(std::size_t(size) * size);
    const auto at = [&](int x, int y) {
        return source[std::size_t(std::clamp(y, 0, height - 1)) * width + std::clamp(x, 0, width - 1)];
    };
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float u = (x + 0.5f) * width / size - 0.5f, v = (y + 0.5f) * height / size - 0.5f;
            const int u0 = int(std::floor(u)), v0 = int(std::floor(v));
            const float fu = u - u0, fv = v - v0;
            const std::uint32_t corners[4] = {at(u0, v0), at(u0 + 1, v0), at(u0, v0 + 1), at(u0 + 1, v0 + 1)};
            const float weights[4] = {(1 - fu) * (1 - fv), fu * (1 - fv), (1 - fu) * fv, fu * fv};
            float alpha = 0, channels[3] = {};
            for (int i = 0; i < 4; ++i) {
                const float a = float(corners[i] >> 24) * weights[i];
                alpha += a;
                for (int c = 0; c < 3; ++c) {
                    channels[c] += float((corners[i] >> (c * 8)) & 255) * a;
                }
            }
            std::uint32_t pixel = std::uint32_t(std::lround(alpha)) << 24;
            for (int c = 0; c < 3 && alpha > 0; ++c) {
                pixel |= std::uint32_t(std::lround(channels[c] / alpha)) << (c * 8);
            }
            result[std::size_t(y) * size + x] = pixel;
        }
    }
    return result;
}

// A round medal, golden or grey, with a smooth edge.
std::vector<std::uint32_t> medal(bool locked, int size) {
    std::vector<std::uint32_t> result(std::size_t(size) * size);
    const std::uint32_t rim = locked ? 0x4a4e58 : 0x8a5f14, face = locked ? 0x7d828e : 0xe2b93f,
                        star = locked ? 0x555a66 : 0xfff2b8;
    const float centre = size / 2.f, outer = size * 0.48f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float dx = x + 0.5f - centre, dy = y + 0.5f - centre, radius = std::hypot(dx, dy);
            // A five-pointed star: the radius of its edge for this direction.
            const float fifth = 6.2831853f / 5;
            float angle = std::fmod(std::atan2(dx, -dy) + 6.2831853f, fifth) / fifth;
            angle = std::abs(angle - 0.5f) * 2; // 1 at a point, 0 between two
            const float edge = size * (0.14f + 0.18f * angle * angle);
            const std::uint32_t colour = radius < edge ? star : radius < outer * 0.84f ? face : rim;
            const float alpha = std::clamp(outer - radius + 0.5f, 0.f, 1.f);
            result[std::size_t(y) * size + x] = std::uint32_t(std::lround(alpha * 255)) << 24 | colour;
        }
    }
    return result;
}
} // namespace

int achievementCount() {
    return int(achievementList().size());
}

int achievementIndex(int id) {
    for (int i = 0; i < achievementCount(); ++i) {
        if (achievementList()[i].id == id) {
            return i;
        }
    }
    return -1;
}

bool achievementUnlocked(int index) {
    return known(index) && states()[index].unlocked != 0;
}

void unlockAchievement(int index) {
    if (!known(index) || states()[index].unlocked) {
        return;
    }
    states()[index].unlocked = std::time(nullptr);
    toasts.push_back(index);
    saveAchievements();
}

int achievementsUnlocked() {
    return int(std::count_if(states().begin(), states().end(), [](const State& s) { return s.unlocked != 0; }));
}

unsigned achievementProgress(int index) {
    return known(index) ? states()[index].progress : 0;
}

void addAchievementProgress(int index, unsigned bits) {
    if (!known(index) || (states()[index].progress & bits) == bits) {
        return;
    }
    states()[index].progress |= bits;
    saveAchievements();
}

void loadAchievements() {
    loaded = true;
    std::ifstream file(achievementsFile());
    for (std::string line; std::getline(file, line);) {
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const bool progress = line.rfind("progress", 0) == 0;
        const int index = achievementIndex(std::atoi(line.c_str() + (progress ? 8 : 0)));
        if (index < 0) {
            continue;
        }
        const long long value = std::atoll(line.c_str() + equals + 1);
        if (progress) {
            states()[index].progress = static_cast<unsigned>(value);
        } else {
            states()[index].unlocked = static_cast<std::time_t>(value);
        }
    }
}

int takeAchievementToast() {
    if (toasts.empty()) {
        return -1;
    }
    const int index = toasts.front();
    toasts.pop_front();
    return index;
}

void setPictureReader(PictureReader reader) {
    pictureReader = std::move(reader);
}

std::shared_ptr<const std::vector<std::uint32_t>> achievementBadge(int index, bool locked) {
    static std::unordered_map<int, std::shared_ptr<const std::vector<std::uint32_t>>> badges;
    if (!known(index)) {
        return nullptr;
    }
    auto& badge = badges[index * 2 + (locked ? 1 : 0)];
    if (!badge) {
        int width = 0, height = 0;
        std::vector<std::uint32_t> pixels;
        if (pictureReader) {
            pixels = pictureReader("achievements/" + std::to_string(achievementList()[index].id) +
                                       (locked ? "_lock.png" : ".png"),
                                   width, height);
        }
        badge = std::make_shared<const std::vector<std::uint32_t>>(
            pixels.empty() ? medal(locked, hdCellSize) : scaled(pixels, width, height, hdCellSize));
    }
    return badge;
}

const char* achievementTitle(int index, int language) {
    return known(index) ? text(index, language).title : "";
}

const char* achievementDescription(int index, int language) {
    return known(index) ? text(index, language).description : "";
}

const char* achievementsTitle(int language) {
    return pick(language, "じっせき", "Achievements", "Succès", "Erfolge", "Obiettivi", "Logros");
}

const char* achievementsUnlockedPage(int language) {
    return pick(language, "たっせい", "Unlocked", "Obtenus", "Erreicht", "Ottenuti", "Conseguidos");
}

const char* achievementsLockedPage(int language) {
    return pick(language, "みたっせい", "Missing", "Manquants", "Fehlend", "Mancanti", "Pendientes");
}

const char* achievementUnlockedBanner(int language) {
    return pick(language, "じっせき かいじょ！", "Achievement unlocked!", "Succès débloqué !", "Erfolg freigeschaltet!",
                "Obiettivo sbloccato!", "¡Logro desbloqueado!");
}

const char* achievementsNone(int language) {
    return pick(language, "なし", "None yet", "Aucun pour l'instant", "Noch keine", "Ancora nessuno",
                "Ninguno todavía");
}
} // namespace pc
