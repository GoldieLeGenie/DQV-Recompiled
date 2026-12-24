#include "Input.hpp"
#include "main/dss/DssCore.hpp"
#include "main/dss/MainHeap.hpp"
#include "nitro/pad.h"
#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <thread>

namespace {
std::uint16_t buttons = 0;
bool folded = false;

std::function<void()>& waitCallback() {
    static std::function<void()> value;
    return value;
}

std::function<void()>& frameCallback() {
    static std::function<void()> value;
    return value;
}

std::array<std::string, 24>& console() {
    static std::array<std::string, 24> value;
    return value;
}
} // namespace

namespace pc {
namespace {
std::uint16_t scriptedButtons = 0;
int scriptedTouchX = -1, scriptedTouchY = 0;
} // namespace

void setScriptedButtons(std::uint16_t value) {
    scriptedButtons = value;
}

void setScriptedTouch(int x, int y) {
    scriptedTouchX = x;
    scriptedTouchY = y;
}

void setButtons(std::uint16_t value) {
    buttons = (value | scriptedButtons) & PAD_ALL;
}

void setFolded(bool value) {
    folded = value;
}

void setTouch(bool down, int x, int y) {
    if (scriptedTouchX >= 0) {
        down = true;
        x = scriptedTouchX;
        y = scriptedTouchY;
    }
    g_TouchPanel.touch_ = down && x >= 0 && x < 256 && y >= 0 && y < 192;
    if (g_TouchPanel.touch_) {
        g_TouchPanel.x_ = x;
        g_TouchPanel.y_ = y;
    }
}

void setWaitCallback(std::function<void()> value) {
    waitCallback() = std::move(value);
}

void setFrameCallback(std::function<void()> value) {
    frameCallback() = std::move(value);
}

void completeNativeFrame() {
    if (frameCallback()) {
        frameCallback()();
    }
}

const std::array<std::string, 24>& debugConsole() {
    return console();
}
} // namespace pc

extern "C" u16 PAD_Read() {
    return buttons;
}

extern "C" BOOL PAD_DetectFold() {
    return folded ? 1 : 0;
}

extern "C" void OS_Wait() {
    if (waitCallback()) {
        waitCallback()();
    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

DebugConsole::DebugConsole() {}

DebugConsole g_DebugConsole;

void DebugConsole::init() {
    for (auto& row : console()) {
        row.assign(32, ' ');
    }
}

void DebugConsole::reset() {
    init();
}

void DebugConsole::clear() {
    init();
}

void DebugConsole::clearRect(int x, int y, int w, int h) {
    for (int row = std::max(y, 0); row < std::min(y + h, 24); ++row) {
        for (int col = std::max(x, 0); col < std::min(x + w, 32); ++col) {
            console()[row][col] = ' ';
        }
    }
}

void DebugConsole::print(int x, int y, const char* text) {
    if (y < 0 || y >= 24) {
        return;
    }
    for (; *text && x < 32; ++text, ++x) {
        if (x >= 0) {
            console()[y][x] = *text;
        }
    }
}

void DebugConsole::printf(int x, int y, const char* format, ...) {
    char buffer[65];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    print(x, y, buffer);
}
