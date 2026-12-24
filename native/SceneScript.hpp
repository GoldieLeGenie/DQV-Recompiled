#pragma once
#include <optional>
#include <string>

namespace pc {
// Diagnostics: jumps to the world map, its vehicles or a chosen battle at given
// game frames (environment variables, off unless present).
class SceneScript {
public:
    SceneScript();
    void beforeFrame(unsigned frame) const;
    // `part`: the game part that starts at `frame` (GlobalGamePart.hpp).
    void changeScene(int part, unsigned frame);

private:
    void readField();
    void readBattle();
    void startField() const;
    void boardVehicle(bool ship) const;

    struct Battle {
        unsigned frame = 0;
        std::string map;
        int monsters[4]{}, counts[4]{}, tile = 0;
    };

    std::optional<unsigned> fieldFrame_, shipFrame_, carpetFrame_;
    bool fieldFromTown_ = false; // fieldFrame_ counts from the town's start
    int symbol_ = -1, shipX_ = -1, shipY_ = -1;
    Battle battle_;
    std::optional<unsigned> fieldStart_, townStart_;
};
} // namespace pc
