// Diagnostics for test runs, driven only by environment variables (a player
// never sets them): every one is off unless its variable is present.
//   DQV_HIDDEN=1                         hidden window, no sound, no frame pacing
//   DQV_END=frame                        stops the game at that frame
//   DQV_VISIT=start:interval[:first[:last[:chapter[:shift]]]]
//                                        loads the floors of dq5ds_floor_list.dat one after the other
//                                        (as the game's own map check, MapPerfCheck); chapter 0 cycles 1..3
//   DQV_START=frame:chapter:map          sets the chapter (script command set_chapter) and starts that map
//   DQV_PART=frame:name                  starts a game part: casino[:slot cost] slimerace slimetouch book surechigai
//                                        field title opening staffroll fin logo, or town:<map>[@entrance]
//   DQV_BATTLE=start:interval:first:last[:count]
//                                        fights monsters first..last one after the other (debug battle start)
//   DQV_FUZZ=seed:start[:touch]          random buttons (and bottom screen touches) from that frame
//                                        or id:<part number> (GlobalGamePart.hpp)
//   DQV_SUGOROKU=frame                   starts the dice game on a sugoroku board map (DQV_PART town:suf2...)
//   DQV_NODAMAGE=1                       the party takes no damage (long random runs keep exploring)
//   DQV_FLAG=frame:kind:index[:value]    sets a game flag (kind: global area local treasure)
//   DQV_PARTY=frame:index[@level],...    replaces the party (characters 1..15, monsters from 16 on, three
//                                        places per kind)
//   DQV_WEAK=1                           the monsters have a single HP left
//   DQV_ACHIEVEMENT=frame:index          unlocks an achievement (its place in the list)
//   DQV_ZOOM=frame:percent,...           sets the zoom setting (the battle's in 16:9 battles) at those frames
#include "Achievements.hpp"
#include "DualScreen.hpp"
#include "Input.hpp"
#include "Settings.hpp"
#include "main/global/Global.hpp"
#include "main/global/GlobalGamePart.hpp"
#include "main/global/StageLink.hpp"
#include "main/global/GlobalSystem.hpp"
#include "main/btl/Encount.hpp"
#include "ov001/town/TownSugorokuManager.hpp"
#include "ov001/town/TownPlayerManager.hpp"
#include "main/town/TownSugorokuInfo.hpp"
#include "main/cmn/CommonPartyInfo.hpp"
#include "main/status/BattleResult.hpp"
#include "ov000/btl/BattleTaskManager.hpp"
#include "ov000/status/MonsterParty.hpp"
#include "main/cmn/PlayerManager.hpp"
#include "main/data/FileLoader.hpp"
#include "main/leveldata/FloorList.hpp"
#include "main/script/CommandParam.hpp"
#include "main/script/ScriptSystemCommand.hpp"
#include "main/status/PartyStatus.hpp"
#include "main/status/GameFlag.hpp"
#include "main/status/StageInfo.hpp"
#include "main/status/StoryStatus.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <vector>

extern int g_nativePartStarts;

namespace pc {
namespace {
std::vector<unsigned> numbers(const char* text) {
    std::vector<unsigned> values;
    for (const char* p = text; p && *p;) {
        char* end = nullptr;
        values.push_back(std::strtoul(p, &end, 0));
        if (end == p) {
            break;
        }
        p = *end ? end + 1 : end;
    }
    return values;
}

const char* variable(const char* name) {
    const char* value = std::getenv(name);
    return value && *value ? value : nullptr;
}

struct Harness {
    bool active = false;
    unsigned end = 0;
    // Floor visits.
    bool visiting = false;
    unsigned visitStart = 0, visitInterval = 0, floor = 1, lastFloor = 0, visitChapter = 0, visits = 0;
    // Story start.
    bool starting = false;
    unsigned startFrame = 0, startChapter = 0;
    std::string startMap;
    // Part start.
    bool parting = false;
    unsigned partFrame = 0;
    std::string part;
    unsigned sugorokuFrame = 0;
    bool noDamage = false;
    GlobalChangePart partChange;
    // Battles.
    bool fighting = false;
    unsigned battleStart = 0, battleInterval = 0, monster = 0, lastMonster = 0, monsterCount = 1,
             nextBattle = 0, battleSince = 0;
    bool inBattle = false;
    // Fuzz.
    bool fuzzing = false, fuzzTouch = false;
    unsigned fuzzStart = 0, holdUntil = 0, touchUntil = 0;
    std::uint16_t held = 0;
    std::mt19937 random;

    // Flags.
    struct FlagSet {
        unsigned frame;
        std::string kind;
        unsigned index, value;
    };

    std::vector<FlagSet> flags;
    std::vector<std::pair<unsigned, unsigned>> party;
    unsigned partyFrame = 0;
    bool weak = false;
    // Camera zoom changes (frame, percent).
    std::vector<std::pair<unsigned, int>> zooms;
    std::string lastMap;
    int partStarts = 0;

    Harness() {
        if (auto* text = variable("DQV_END")) {
            end = std::strtoul(text, nullptr, 0);
            active = true;
        }
        if (auto* text = variable("DQV_VISIT")) {
            const auto v = numbers(text);
            if (v.size() >= 2) {
                visiting = active = true;
                visitStart = v[0];
                visitInterval = v[1];
                if (v.size() > 2) {
                    floor = v[2];
                }
                lastFloor = v.size() > 3 ? v[3] : 100000;
                if (v.size() > 4) {
                    visitChapter = v[4];
                }
                if (v.size() > 5) {
                    visits = v[5]; // shifts the age/time cycle (another pass)
                }
            }
        }
        if (auto* text = variable("DQV_START")) {
            const std::string s = text;
            const auto a = s.find(':'), b = s.find(':', a + 1);
            if (a != std::string::npos && b != std::string::npos) {
                starting = active = true;
                startFrame = std::strtoul(s.c_str(), nullptr, 0);
                startChapter = std::strtoul(s.c_str() + a + 1, nullptr, 0);
                startMap = s.substr(b + 1);
            }
        }
        if (auto* text = variable("DQV_PART")) {
            const std::string s = text;
            const auto a = s.find(':');
            if (a != std::string::npos) {
                parting = active = true;
                partFrame = std::strtoul(s.c_str(), nullptr, 0);
                part = s.substr(a + 1);
            }
        }
        if (variable("DQV_NODAMAGE")) {
            noDamage = active = true;
        }
        if (auto* text = variable("DQV_SUGOROKU")) {
            sugorokuFrame = std::strtoul(text, nullptr, 0);
            active = true;
        }
        if (auto* text = variable("DQV_BATTLE")) {
            const auto v = numbers(text);
            if (v.size() >= 4) {
                fighting = active = true;
                battleStart = nextBattle = v[0];
                battleInterval = v[1];
                monster = v[2];
                lastMonster = v[3];
                if (v.size() > 4) {
                    monsterCount = v[4];
                }
            }
        }
        if (auto* text = variable("DQV_FUZZ")) {
            const auto v = numbers(text);
            if (v.size() >= 2) {
                fuzzing = active = true;
                random.seed(v[0]);
                fuzzStart = v[1];
                fuzzTouch = v.size() > 2 && v[2];
            }
        }
        if (auto* text = variable("DQV_ZOOM")) {
            const auto v = numbers(text);
            for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
                zooms.emplace_back(v[i], int(v[i + 1]));
            }
            active = active || !zooms.empty();
        }
        if (auto* text = variable("DQV_PARTY")) {
            char* p = nullptr;
            partyFrame = std::strtoul(text, &p, 10);
            while (*p) {
                const unsigned index = std::strtoul(p + 1, &p, 10);
                party.emplace_back(index, *p == '@' ? std::strtoul(p + 1, &p, 10) : 0);
            }
            active = true;
        }
        weak = variable("DQV_WEAK") != nullptr;
        active = active || weak;
        if (auto* text = variable("DQV_FLAG")) {
            // frame:kind:index[:value];...
            for (const char* p = text; *p;) {
                const char* stop = std::strchr(p, ';');
                std::string item(p, stop ? stop : p + std::strlen(p));
                const auto a = item.find(':'), b = item.find(':', a + 1);
                if (a != std::string::npos && b != std::string::npos) {
                    FlagSet set{unsigned(std::strtoul(item.c_str(), nullptr, 0)),
                                item.substr(a + 1, b - a - 1), 0, 1};
                    set.index = std::strtoul(item.c_str() + b + 1, nullptr, 0);
                    const auto c = item.find(':', b + 1);
                    if (c != std::string::npos) {
                        set.value = std::strtoul(item.c_str() + c + 1, nullptr, 0);
                    }
                    flags.push_back(set);
                    active = true;
                }
                p = stop ? stop + 1 : p + std::strlen(p);
            }
        }
    }

    static dq5::level::FloorList* floorRecord(unsigned index) {
        using dq5::level::FloorList;
        if (index >= FloorList::binary_.record_) {
            return nullptr;
        }
        return static_cast<FloorList*>(FloorList::binary_.getRecord(
            int(index), FloorList::addr_, FloorList::filename_, FloorList::loadSwitch_));
    }

    void startTown(const char* name, unsigned chapter, bool night) {
        status::g_Story.setChapter(dq5::CHAPTER_NO(chapter));
        status::g_StageInfo.timeZone_ = night ? TIME_ZONE_NIGHT : TIME_ZONE_DAYTIME;
        status::g_Party.clear();
        status::g_Party.add(1, true);
        cmn::PlayerManager::setLock(true);
        util::StageLink::resetTownExitIndex();
        g_Global.startTown(name);
        status::g_StageInfo.flagMapChange_ = 1;
    }

    void visit(unsigned frame) {
        if (frame < visitStart || (frame - visitStart) % visitInterval) {
            return;
        }
        for (; floor <= lastFloor; ++floor) {
            const auto* record = floorRecord(floor);
            if (!record) {
                floor = lastFloor + 1;
                break;
            }
            char name[16]{};
            std::memcpy(name, record->floor, sizeof(record->floor));
            if (!name[0]) {
                continue;
            }
            char path[0x80];
            std::snprintf(path, sizeof path, "data/map/%s.lz", name);
            if (!dss::g_File.isExist(path, dss::File::None)) {
                continue;
            }
            const unsigned chapter = visitChapter ? visitChapter : 1 + visits % 3;
            const bool night = (visits / 3) % 2 != 0;
            std::cout << "Harness visit floor " << floor << " (" << record->floorIndex << ") " << name
                      << " chapter " << chapter << (night ? " night" : " day") << ", frame " << frame
                      << std::endl;
            startTown(name, chapter, night);
            ++floor;
            ++visits;
            return;
        }
        std::cout << "Harness visits done, frame " << frame << std::endl;
        visiting = false;
    }

    // Arrives through one of the map's entrances (the first by default), as
    // from the map it leads to: without one the hero keeps the coordinates of
    // the previous map, off the ground, and walks through the scenery.
    void startTownAtEntrance(const std::string& text) {
        const auto at = text.find('@');
        const std::string name = text.substr(0, at);
        const unsigned chosen = at == std::string::npos ? 0 : unsigned(std::atoi(text.c_str() + at + 1));
        const int map = g_Global.getMapNameIdByName(name.c_str());
        const auto& links = util::StageLink::mapLink_;
        const auto* index = static_cast<const MAP_LINK_IDX*>(links.m_idx);
        std::vector<int> entrances;
        for (unsigned i = 0; i < links.m_ndata; ++i) {
            const auto* table = reinterpret_cast<const MAP_LINK_TBL*>(static_cast<const char*>(links.m_data) +
                                                                     index[i].tbl_ofs);
            for (unsigned k = 0; k < index[i].n_exit; ++k) {
                if (map && table[k].map_id == map) {
                    std::cout << "Harness entrance " << name << '@' << entrances.size() << " from map "
                              << index[i].map_id << std::endl;
                    entrances.push_back(table[k].target_id);
                }
            }
        }
        util::StageLink::resetTownExitIndex();
        if (chosen < entrances.size()) {
            util::StageLink::setTownExitIndex(entrances[chosen]);
        }
        g_Global.startTown(name.c_str());
    }

    void startPart(unsigned frame) {
        std::cout << "Harness part " << part << ", frame " << frame << std::endl;
        if (part.rfind("casino", 0) == 0) {
            // casino: poker; casino:1, casino:10, casino:100: the slot machines of that cost.
            status::g_Party.setCasinoCoin(50000);
            g_Global.setMinigame(part.size() > 7 ? std::atoi(part.c_str() + 7) : 0);
            g_Global.setGameStatus(0);
            g_Global.startCasino();
        } else if (part == "slimerace") {
            g_Global.startSlimeRace();
        } else if (part == "slimetouch") {
            g_Global.startSlimeTouch();
        } else if (part == "book") {
            // The book opens on the first defeated monster: every entry is filled
            // (its item is used on the world map, and the game returns there).
            for (int i = 0; i < 202; ++i) {
                status::g_BattleResult.result_[i].monsterCount_ = std::uint16_t(1 + i % 20);
                status::g_BattleResult.setMonsterEncount(unsigned(i), true);
                status::g_BattleResult.result_[i].level_ = 1;
            }
            g_Global.prevPartTown_ = 0;
            g_Global.startBook();
        } else if (part == "surechigai") {
            g_Global.startSurechigai();
        } else if (part == "field") {
            cmn::PlayerManager::setLock(false);
            g_Global.startField();
        } else if (part == "title") {
            g_Global.startTitle();
        } else if (part == "opening") {
            g_Global.startOpeningStaff();
        } else if (part == "staffroll") {
            g_Global.startStaffroll();
        } else if (part == "fin") {
            g_Global.startFin();
        } else if (part == "logo") {
            g_Global.startLogo();
        } else if (part.rfind("id:", 0) == 0) {
            partChange.setNextPart(std::atoi(part.c_str() + 3));
            g_GlobalGamePartManager.addPart(&partChange);
            g_Global.fadeOutBlack(30, true);
        } else if (part.rfind("town:", 0) == 0) {
            startTownAtEntrance(part.substr(5));
        } else {
            std::cout << "Harness: unknown part\n";
        }
    }

    void battle(unsigned frame) {
        if (frame < nextBattle) {
            return;
        }
        const int current = int(gGlobalSystem.getCurrentPart());
        if (current == BATTLE_PART) {
            if (!inBattle) {
                inBattle = true;
                battleSince = frame;
            }
            // A battle the random inputs do not finish ends as the game's battle test ends it.
            if (frame - battleSince == battleInterval * 2 && !btl::taskManager_.checkTask(7) &&
                !btl::taskManager_.checkTask(8)) {
                std::cout << "Harness battle ended by the harness, frame " << frame << std::endl;
                g_Global.endBattle(false);
                btl::taskManager_.setNextTask(8);
            }
            nextBattle = frame + 30;
            return;
        }
        inBattle = false;
        if (monster > lastMonster) {
            std::cout << "Harness battles done, frame " << frame << std::endl;
            fighting = false;
            return;
        }
        {
            // Ids without a sprite (LinkList {0,0}: 56, 59...) are not monsters.
            char path[64];
            std::snprintf(path, sizeof path, "data/monster/m%03u.tex.lz", monster);
            if (!dss::g_File.isExist(path, dss::File::None)) {
                std::cout << "Harness skips monster " << monster << std::endl;
                ++monster;
                return;
            }
        }
        std::cout << "Harness battle monster " << monster << " x" << monsterCount << ", frame " << frame
                  << std::endl;
        auto* encount = btl::Encount::getSingleton();
        for (int i = 0; i < 4; ++i) {
            encount->monsterIndex_[i] = i == 0 ? int(monster) : 0;
            encount->monsterCount_[i] = i == 0 ? int(monsterCount) : 0;
        }
        encount->encountData_.tileLevel_ = 99;
        status::PartyStatusUtility::setNoDamageEnable(1);
        status::g_BattleResult.setDisablePlayerDemolition(true);
        g_Global.directStartBattle();
        ++monster;
        nextBattle = frame + battleInterval;
    }

    void fuzz(unsigned frame) {
        if (frame < fuzzStart) {
            return;
        }
        if (frame >= holdUntil) {
            const unsigned roll = random() % 100;
            std::uint16_t mask = 0;
            if (roll < 30) {
                mask = 1; // A
            } else if (roll < 40) {
                mask = 2; // B
            } else if (roll < 80) {
                mask = std::uint16_t(16 << (random() % 4)); // a direction
            } else if (roll < 84) {
                mask = 1024; // X: menu
            } else if (roll < 87) {
                mask = 2048; // Y
            } else if (roll < 89) {
                mask = 256 << (random() % 2); // R or L
            } else if (roll < 90) {
                mask = 8; // Start
            } else if (roll < 91) {
                mask = 4; // Select
            } else {
                mask = 0;
            }
            if ((mask & 0xf0) && random() % 4 == 0) {
                mask |= random() % 2 ? 1 : 2;
            }
            held = mask;
            holdUntil = frame + ((mask & 0xf0) ? 8 + random() % 60 : 2 + random() % 8);
            // Release between presses so menus see a new press.
            if (!(mask & 0xf0)) {
                holdUntil += 0;
            }
        }
        pc::setScriptedButtons(frame + 1 == holdUntil && !(held & 0xf0) ? 0 : held);
        if (fuzzTouch) {
            if (frame >= touchUntil) {
                if (random() % 3 == 0) {
                    pc::setScriptedTouch(int(random() % 256), int(random() % 192));
                } else {
                    pc::setScriptedTouch(-1, 0);
                }
                touchUntil = frame + 1 + random() % 20;
            }
        }
    }

    void setFlag(const FlagSet& set) {
        std::cout << "Harness flag " << set.kind << ' ' << set.index << '=' << set.value << std::endl;
        if (set.kind == "global") {
            set.value ? g_GlobalFlag.set(int(set.index)) : g_GlobalFlag.remove(int(set.index));
        } else if (set.kind == "area") {
            set.value ? g_AreaFlag.set(int(set.index)) : g_AreaFlag.remove(int(set.index));
        } else if (set.kind == "local") {
            set.value ? g_LocalFlag.set(int(set.index)) : g_LocalFlag.remove(int(set.index));
        } else if (set.kind == "treasure") {
            set.value ? status::g_StageInfo.setFurnFlag(int(set.index)) : status::g_StageInfo.removeFurnFlag(int(set.index));
        }
    }

    void setParty() {
        status::g_Party.clear();
        for (const auto& [index, level] : party) {
            status::g_Party.add(int(index), true);
            const int last = status::g_Party.partyStatusData_.getCount() - 1;
            for (int i = 0; i < 10 && level; ++i) {
                auto& have = status::g_Party.partyStatusData_.playerStatus_[i].haveStatusInfo_.haveStatus_;
                if (have.playerIndex_ == index) {
                    have.debugLevelup(int(level));
                }
            }
            std::cout << "Harness party " << index << '@' << level << ", member " << last << std::endl;
        }
    }

    static void weakenMonsters() {
        if (gGlobalSystem.getCurrentPart() != BATTLE_PART) {
            return;
        }
        for (int i = 0; i < status::g_Monster.monsterCount_; ++i) {
            auto& hp = status::g_Monster.monster_[i].haveStatusInfo_.haveStatus_.baseStatus_.hp_;
            hp = hp > 1 ? 1 : hp;
        }
    }

    // Returns false to stop the game.
    bool frame(unsigned frame) {
        if (!active) {
            return true;
        }
        if (end && frame >= end) {
            std::cout << "Harness end, frame " << frame << std::endl;
            return false;
        }
        const char* map = g_Global.nextMapName;
        if (lastMap != map) {
            lastMap = map;
            std::cout << "Map " << lastMap << ", frame " << frame << std::endl;
        }
        if (partStarts != g_nativePartStarts) {
            partStarts = g_nativePartStarts;
            std::cout << "Part " << gGlobalSystem.getCurrentPart() << " started, frame " << frame
                      << std::endl;
        }
        if (frame % 5000 == 0) {
            std::cout << "Frame " << frame << ", part " << gGlobalSystem.getCurrentPart() << ", map " << map
                      << std::endl;
        }
        for (const auto& set : flags) {
            if (set.frame == frame) {
                setFlag(set);
            }
        }
        if (!party.empty() && frame == partyFrame) {
            setParty();
        }
        if (weak) {
            weakenMonsters();
        }
        for (const auto& zoom : zooms) {
            if (zoom.first == frame) {
                pc::zoomCamera(zoom.second - (pc::wideBattleFrame() ? pc::gameSettings().battleZoom
                                                                  : pc::gameSettings().cameraZoom));
            }
        }
        if (starting && frame == startFrame) {
            std::cout << "Harness start chapter " << startChapter << " at " << startMap << ", frame " << frame
                      << std::endl;
            PARAM_SET_CHAPTER param{startChapter};
            cmd_set_chapter(&param);
            cmn::PlayerManager::setLock(false);
            util::StageLink::resetTownExitIndex();
            g_Global.startTown(startMap.c_str());
            status::g_StageInfo.flagMapChange_ = 1;
        }
        if (noDamage && frame % 60 == 0) {
            status::PartyStatusUtility::setNoDamageEnable(1);
            status::g_BattleResult.setDisablePlayerDemolition(true);
        }
        if (parting && frame == partFrame) {
            startPart(frame);
        }
        if (sugorokuFrame && frame == sugorokuFrame) {
            auto& sugoroku = twn::TownSugorokuManager::getSingleton();
            const bool stage = gGlobalSystem.getCurrentPart() == TOWN_PART && sugoroku.isSugorokuStage();
            std::cout << "Harness sugoroku " << (stage ? "start" : "(not a board)") << ", frame " << frame
                      << std::endl;
            if (stage) {
                // As the board's attendant does (shop command 5): the game starts on reloading the board.
                const int board = g_Global.nextMapNameId;
                cmn::g_cmnPartyInfo.setKeep(true, board, false);
                twn::g_SugorokuInfo.endMapId_ = board;
                twn::g_SugorokuInfo.endMapPos_ = twn::TownPlayerManager::getSingleton().getPosition();
                twn::g_SugorokuInfo.endMapIdx_ = short(twn::TownPlayerManager::getSingleton().getDirection());
                twn::g_SugorokuInfo.continueState_ = twn::TownSugorokuInfo::START_SUGOROKU;
                g_Global.startTown(board);
            }
        }
        if (visiting) {
            visit(frame);
        }
        if (fighting) {
            battle(frame);
        }
        if (fuzzing) {
            fuzz(frame);
        }
        return true;
    }
};

Harness& harness() {
    static Harness value;
    return value;
}
} // namespace

bool harnessActive() {
    return harness().active || variable("DQV_HIDDEN");
}

bool harnessHidden() {
    return variable("DQV_HIDDEN") != nullptr;
}

bool harnessFrame(unsigned frame) {
    if (const char* text = std::getenv("DQV_ACHIEVEMENT")) {
        const char* index = std::strchr(text, ':');
        if (index && frame == std::strtoul(text, nullptr, 0)) {
            unlockAchievement(std::atoi(index + 1));
        }
    }
    return harness().frame(frame);
}
} // namespace pc
