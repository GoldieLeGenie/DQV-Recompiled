#pragma once
#include <optional>
#include <vector>

namespace pc {
class GameWindow;

// Scripted input and screenshots can use absolute frames or time since field entry.
class FrameScript {
public:
    FrameScript();
    void beforeFrame(GameWindow& window, unsigned frame) const;

    void changeScene(bool field, unsigned frame) {
        if (field) {
            fieldStart = frame;
        } else {
            fieldStart.reset();
        }
    }

private:
    struct Press {
        unsigned frame, mask, frames;
        bool field;
    };

    std::vector<Press> presses;
    std::vector<unsigned> shots, fieldShots;
    std::optional<unsigned> fieldStart;
};
} // namespace pc
