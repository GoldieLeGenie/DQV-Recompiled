#include "SceneScript.hpp"
#include "main/btl/Encount.hpp"
#include "main/global/Global.hpp"
#include "main/global/GlobalGamePart.hpp"
#include "main/global/StageLink.hpp"
#include "main/part/BattleMenuPart.hpp"
#include "main/status/StoryStatus.hpp"
#include "ov005/fld/FieldPlayerManager.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace pc {
SceneScript::SceneScript() {
    readField();
    readBattle();
}

// DQV_FIELD_TEST=frame[:symbol] leaves the current town for the world map at
// that frame (t+frame: frames into the town), beside that world map symbol (a
// town); DQV_FIELD_NOENCOUNT=1 without encounters. N frames into the world map,
// DQV_FIELD_SHIP=N[:x:y] boards the ship (at that place, in world pixels) and
// DQV_FIELD_CARPET=N takes off on the carpet.
void SceneScript::readField() {
    char* end = nullptr;
    if (const char* test = std::getenv("DQV_FIELD_TEST")) {
        if (test[0] == 't' && test[1] == '+') {
            fieldFromTown_ = true;
            test += 2;
        }
        fieldFrame_ = std::strtoul(test, &end, 10);
        if (*end == ':') {
            symbol_ = int(std::strtol(end + 1, &end, 0));
        }
    }
    if (const char* ship = std::getenv("DQV_FIELD_SHIP")) {
        shipFrame_ = std::strtoul(ship, &end, 10);
        if (*end == ':') {
            shipX_ = int(std::strtol(end + 1, &end, 0));
        }
        if (*end == ':') {
            shipY_ = int(std::strtol(end + 1, &end, 0));
        }
    }
    if (const char* carpet = std::getenv("DQV_FIELD_CARPET")) {
        carpetFrame_ = std::strtoul(carpet, nullptr, 10);
    }
}

// DQV_BATTLE_WITH=frame:btlmap:monster*count,... starts that battle at that game
// frame (up to four groups, e.g. 4500:btlca1:1*3,2*1), or frame:btlmap:#tile an
// encounter of that encounter tile; the party takes no damage.
void SceneScript::readBattle() {
    const char* spec = std::getenv("DQV_BATTLE_WITH");
    if (!spec) {
        return;
    }
    char* end = nullptr;
    battle_.frame = std::strtoul(spec, &end, 10);
    const char* map = *end == ':' ? end + 1 : end;
    const char* list = std::strchr(map, ':');
    battle_.map.assign(map, list ? std::size_t(list - map) : std::strlen(map));
    if (list && list[1] == '#') {
        battle_.tile = std::atoi(list + 2);
        return;
    }
    for (int group = 0; list && *list && group < 4; ++group) {
        battle_.monsters[group] = int(std::strtol(list + 1, &end, 10));
        battle_.counts[group] = 1;
        if (*end == '*') {
            battle_.counts[group] = int(std::strtol(end + 1, &end, 10));
        }
        list = end;
    }
}

void SceneScript::changeScene(int part, unsigned frame) {
    fieldStart_ = part == FIELD_PART ? std::optional(frame) : std::nullopt;
    townStart_ = part == TOWN_PART ? std::optional(frame) : std::nullopt;
}

void SceneScript::startField() const {
    std::cout << "Field test: symbol " << symbol_ << '\n';
    util::StageLink::setFieldSymbolIndex(symbol_);
    if (std::getenv("DQV_FIELD_NOENCOUNT")) {
        btl::Encount::getSingleton()->enable_ = 0;
    }
    g_Global.startField();
}

void SceneScript::boardVehicle(bool ship) const {
    auto& player = fld::FieldPlayerManager::getSingleton();
    if (ship) {
        if (shipX_ >= 0 && shipY_ >= 0) {
            player.position_.vx.value = shipX_ << 12;
            player.position_.vy.value = shipY_ << 12;
        }
        status::g_Story.setVehicleEnable(1, true);
        player.player_.fieldActionShip_.scriptStart();
    } else {
        player.player_.fieldActionCarpet_.setStart();
    }
    std::cout << "Field vehicle at " << (player.position_.vx.value >> 12) << ','
              << (player.position_.vy.value >> 12) << '\n';
}

void SceneScript::beforeFrame(unsigned frame) const {
    if (fieldFrame_ && (!fieldFromTown_ || townStart_) &&
        frame - (fieldFromTown_ ? *townStart_ : 0) == *fieldFrame_) {
        startField();
    }
    if (fieldStart_ && shipFrame_ && frame - *fieldStart_ == *shipFrame_) {
        boardVehicle(true);
    } else if (fieldStart_ && carpetFrame_ && frame - *fieldStart_ == *carpetFrame_) {
        boardVehicle(false);
    }
    if (!battle_.map.empty() && frame == battle_.frame) {
        std::cout << "Test battle on " << battle_.map << '\n';
        startTestBattle(battle_.map.c_str(), battle_.monsters, battle_.counts, battle_.tile);
    }
}
} // namespace pc
