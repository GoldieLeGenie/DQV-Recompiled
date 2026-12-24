#include "Settings.hpp"
#include "SaveStore.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace pc {
namespace {
std::filesystem::path settingsFile() {
    return saveDirectory() / "settings.ini";
}

bool settingsLoaded = false;
} // namespace

void loadSettings() {
    settingsLoaded = true;
    std::ifstream file(settingsFile());
    auto& s = gameSettings();
    for (std::string line; std::getline(file, line);) {
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const auto key = line.substr(0, equals);
        int value = 0;
        try {
            value = std::stoi(line.substr(equals + 1));
        } catch (...) {
            continue;
        }
        if (key == "language") {
            s.language = std::clamp(value, 0, 5);
        } else if (key == "showFps") {
            s.showFps = value != 0;
        } else if (key == "fullscreen") {
            s.fullscreen = value != 0;
        } else if (key == "windowSize") {
            s.windowSize = std::clamp(value, 0, windowSizeCount - 1);
        } else if (key == "wide") {
            s.wide = value != 0;
        } else if (key == "battleLayout") {
            s.battleLayout = std::clamp(value, 0, battleLayoutCount - 1);
        } else if (key == "wideBattles" && value == 0) {
            s.battleLayout = battleDsScreens; // earlier versions
        } else if (key == "battleCloseness") {
            s.battleZoom = std::clamp(value, battleZoomMin, battleZoomMax);
        } else if (key == "stretch") {
            s.stretch = value != 0;
        } else if (key == "vsync") {
            s.vsync = value != 0;
        } else if (key == "quality") {
            s.quality = std::clamp(value, 0, 4);
        } else if (key == "smoothTextures") {
            s.smoothTextures = value != 0;
        } else if (key == "smoothSprites") {
            s.smoothSprites = value != 0;
        } else if (key == "volume") {
            s.volume = std::clamp(value, 0, 100);
        } else if (key == "textSpeed") {
            s.textSpeed = std::clamp(value, 0, textSpeedCount - 1);
        } else if (key == "frameRate") {
            s.frameRate = std::clamp(value, 0, frameRateCount - 1);
        } else if (key == "battleBoost") {
            s.battleBoost = std::clamp(value, 0, 3);
        } else if (key == "cameraZoom") {
            s.cameraZoom = std::clamp(value, cameraZoomMin, cameraZoomMax);
        } else if (key == "mobileSound") {
            s.mobileSound = value != 0;
        } else if (key.rfind("key", 0) == 0 && key.size() > 3) {
            const int i = std::atoi(key.c_str() + 3);
            if (i >= 0 && i < controlCount) {
                s.keys[i] = static_cast<unsigned>(std::stoul(line.substr(equals + 1)));
            }
        } else if (key.rfind("pad", 0) == 0 && key.size() > 3) {
            const int i = std::atoi(key.c_str() + 3);
            if (i >= 0 && i < controlCount) {
                s.pads[i] = value;
            }
        }
    }
}

void saveSettings() {
    if (!settingsLoaded) {
        return;
    }
    const auto path = settingsFile();
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::trunc);
    const auto& s = gameSettings();
    file << "language=" << s.language << '\n';
    file << "showFps=" << s.showFps << '\n';
    file << "fullscreen=" << s.fullscreen << '\n';
    file << "windowSize=" << s.windowSize << '\n';
    file << "wide=" << s.wide << '\n';
    file << "battleLayout=" << s.battleLayout << '\n';
    file << "battleCloseness=" << s.battleZoom << '\n';
    file << "stretch=" << s.stretch << '\n';
    file << "vsync=" << s.vsync << '\n';
    file << "quality=" << s.quality << '\n';
    file << "smoothTextures=" << s.smoothTextures << '\n';
    file << "smoothSprites=" << s.smoothSprites << '\n';
    file << "volume=" << s.volume << '\n';
    file << "textSpeed=" << s.textSpeed << '\n';
    file << "frameRate=" << s.frameRate << '\n';
    file << "battleBoost=" << s.battleBoost << '\n';
    file << "cameraZoom=" << s.cameraZoom << '\n';
    file << "mobileSound=" << s.mobileSound << '\n';
    for (int i = 0; i < controlCount; ++i) {
        file << "key" << i << "=" << s.keys[i] << "\npad" << i << "=" << s.pads[i] << "\n";
    }
}
} // namespace pc
