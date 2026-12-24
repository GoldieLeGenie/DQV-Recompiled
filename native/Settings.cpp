#include "Settings.hpp"
#include "DualScreen.hpp"
#include <algorithm>
#include <atomic>

namespace pc {
GameSettings& gameSettings() {
    static GameSettings settings;
    return settings;
}

namespace {
int waitingPage = -1;
int waitingAction = -1;
bool applyRequested = false;
std::atomic<bool> partyChatRequest = false;
} // namespace

void setPartyChatRequest(bool pressed) {
    partyChatRequest = pressed;
}

bool takePartyChatRequest() {
    return partyChatRequest.exchange(false);
}

void startRebind(int page, int action) {
    waitingPage = page;
    waitingAction = action;
}

bool rebindWaiting() {
    return waitingPage >= 0;
}

void cancelRebind() {
    waitingPage = waitingAction = -1;
}

int rebindPage() {
    return waitingPage;
}

int rebindAction() {
    return waitingAction;
}

void resetControls(int page) {
    const GameSettings defaults;
    auto& s = gameSettings();
    for (int i = 0; i < controlCount; ++i) {
        if (page == pageKeyboard) {
            s.keys[i] = defaults.keys[i];
        }
        if (page == pageGamepad) {
            s.pads[i] = defaults.pads[i];
        }
    }
}

bool changeSetting(int item, int step) {
    auto& s = gameSettings();
    auto cycle = [step](int value, int low, int high) {
        const int next = value + step;
        if (next < low) {
            return high;
        }
        if (next > high) {
            return low;
        }
        return next;
    };
    auto adjust = [](int& value, int delta, int low, int high) {
        const int before = value;
        value = std::clamp(value + delta, low, high);
        return value != before;
    };
    switch (item) {
        case settingLanguage:
            s.language = cycle(s.language, 0, 5);
            return true;
        case settingFps:
            s.showFps = !s.showFps;
            return true;
        case settingMobileSound:
            s.mobileSound = !s.mobileSound;
            return true;
        case settingFullscreen:
            s.fullscreen = !s.fullscreen;
            return true;
        case settingWindowSize:
            s.windowSize = cycle(s.windowSize, 0, windowSizeCount - 1);
            return true;
        case settingPicture:
            s.wide = !s.wide;
            return true;
        case settingBattleView:
            s.battleLayout = cycle(s.battleLayout, 0, battleLayoutCount - 1);
            return true;
        case settingBattleZoom:
            return adjust(s.battleZoom, step * 10, battleZoomMin, battleZoomMax);
        case settingStretch:
            s.stretch = !s.stretch;
            return true;
        case settingVsync:
            s.vsync = !s.vsync;
            return true;
        case settingQuality:
            s.quality = cycle(s.quality, 0, 4);
            return true;
        case settingTextures:
            s.smoothTextures = !s.smoothTextures;
            return true;
        case settingSprites:
            s.smoothSprites = !s.smoothSprites;
            return true;
        case settingVolume:
            return adjust(s.volume, step * 10, 0, 100);
        case settingTextSpeed:
            return adjust(s.textSpeed, step, 0, textSpeedCount - 1);
        case settingFrameRate:
            s.frameRate = cycle(s.frameRate, 0, frameRateCount - 1);
            return true;
        case settingCameraZoom:
            return adjust(s.cameraZoom, step * 10, cameraZoomMin, cameraZoomMax);
        case settingBattleBoost:
            return adjust(s.battleBoost, step, 0, 3);
    }
    return false;
}

void zoomCamera(int step) {
    auto& s = gameSettings();
    if (wideBattleFrame()) {
        s.battleZoom = std::clamp(s.battleZoom + step, battleZoomMin, battleZoomMax);
        return;
    }
    s.cameraZoom = std::clamp(s.cameraZoom + step, cameraZoomMin, cameraZoomMax);
}

void requestSettingsApply() {
    applyRequested = true;
}

bool takeSettingsApply() {
    const bool requested = applyRequested;
    applyRequested = false;
    return requested;
}
} // namespace pc
