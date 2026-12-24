#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <string>

namespace pc {
void setButtons(std::uint16_t buttons);
void setScriptedButtons(std::uint16_t buttons);
// Diagnostics: a touch held at x,y of the bottom screen (x < 0: none).
void setScriptedTouch(int x, int y);
void setFolded(bool folded);
void setTouch(bool down, int x, int y);
void setWaitCallback(std::function<void()> callback);
void setFrameCallback(std::function<void()> callback);
void completeNativeFrame();
const std::array<std::string, 24>& debugConsole();
} // namespace pc
