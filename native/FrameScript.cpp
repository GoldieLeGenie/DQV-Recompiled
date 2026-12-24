#include "FrameScript.hpp"
#include "GameWindow.hpp"
#include "Input.hpp"
#include "SaveStore.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace pc {
FrameScript::FrameScript() {
    // Diagnostic: DQV_PRESS=frame:mask[:frames],... holds DS buttons (A=1 B=2 Select=4 Start=8
    // Right=16 Left=32 Up=64 Down=128 R=256 L=512 X=1024 Y=2048) at those game frames
    // (f+frame: frames into the world map).
    if (const char* script = std::getenv("DQV_PRESS")) {
        for (const char* p = script; *p;) {
            Press press{0, 0, 6, false};
            char* end = nullptr;
            if (p[0] == 'f' && p[1] == '+') {
                press.field = true;
                p += 2;
            }
            press.frame = std::strtoul(p, &end, 10);
            if (*end == ':') {
                press.mask = std::strtoul(end + 1, &end, 0);
            }
            if (*end == ':') {
                press.frames = std::strtoul(end + 1, &end, 10);
            }
            presses.push_back(press);
            p = *end ? end + 1 : end;
        }
    }
    // Diagnostic: DQV_SHOTS=frame,frame,... saves the picture of those game
    // frames as shot-FRAME.png beside the save file; f+N is N frames into
    // the world map.
    if (const char* list = std::getenv("DQV_SHOTS")) {
        for (const char* p = list; *p;) {
            const bool field = p[0] == 'f' && p[1] == '+';
            if (field) {
                p += 2;
            }
            char* end = nullptr;
            (field ? fieldShots : shots).push_back(unsigned(std::strtoul(p, &end, 10)));
            p = *end ? end + 1 : end;
        }
    }
}

void FrameScript::beforeFrame(GameWindow& window, unsigned frame) const {
    if (std::find(shots.begin(), shots.end(), frame) != shots.end() ||
        (fieldStart.has_value() &&
         std::find(fieldShots.begin(), fieldShots.end(), frame - *fieldStart) != fieldShots.end())) {
        window.screenshot((pc::saveDirectory() / ("shot-" + std::to_string(frame) + ".png")).string());
    }
    if (!presses.empty()) {
        unsigned mask = 0;
        for (const auto& press : presses) {
            if (press.field && !fieldStart) {
                continue;
            }
            const unsigned at = press.field ? frame - *fieldStart : frame;
            if (at >= press.frame && at < press.frame + press.frames) {
                mask |= press.mask;
            }
        }
        pc::setScriptedButtons(static_cast<std::uint16_t>(mask));
        // Scripted runs: the journal tells which frame the game is at (window captures wait for it).
        if (frame % 30 == 0) {
            std::cout << "Frame " << frame << '\n';
        }
    }
}
} // namespace pc
