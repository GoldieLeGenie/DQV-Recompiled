#pragma once
#include <globaldefs.h>
#include "main/global/GlobalGamePart.hpp"

// Debug battle launcher
struct BattleMenuPart : args::GamePart {
    int mode_;                                  // 0x04  0: encount, 1: select
    int x_;                                     // 0x08
    int y_;                                     // 0x0C
    int cursor_;                                // 0x10
    int tileId_;                                // 0x14
    int timeZone_;                              // 0x18
    int group_;                                 // 0x1C
    int monster_[4];                            // 0x20
    int count_[4];                              // 0x30
    int isStart_;                               // 0x40

    BattleMenuPart();
    virtual void initialize();
    virtual void terminate();
    virtual void onExecutePart();
    virtual void onDrawPart();
    virtual void onWindowPart();
    virtual void onDebugPart();
    void updateEncountMode();                    // encount mode input
    void updateSelectMode();                    // select mode input
    void drawEncountMode();                    // encount mode draw
    void drawSelectMode();                    // select mode draw
};

extern BattleMenuPart g_BattleMenuPart;
#ifdef DQV_NATIVE
// Diagnostic (DQV_BATTLE_WITH): starts a battle against up to four monster groups
// on a battle map (data/btlmap name, e.g. btlca1), or an encounter of an
// encounter tile (tile > 0); the party takes no damage.
void startTestBattle(const char* map, const int* monsters, const int* counts, int tile);
#endif
