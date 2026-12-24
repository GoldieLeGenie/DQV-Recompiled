#pragma once
#include <globaldefs.h>
#include "main/debug/DebugDisplay.hpp"
#include "main/status/HaveStatusInfo.hpp"

// Debug battle page: status of one player or monster
struct DebugBattleInfo : DebugDisplay {
    // vtable                                   // 0x00
    int type_;                                  // 0x04  1: player, 2: monster
    int index_;                                 // 0x08
    int blink_;                                 // 0x0C  frames the target arrow blinks
    int showStatusChange_;                                 // 0x10
    int showHeap_;                              // 0x14
    int showLog_;                               // 0x18

    DebugBattleInfo();
    virtual void initialize();
    virtual void draw();
    void drawMemoryInfo(int x, int y);        // free heap / VRAM
    void drawStatusInfo(int x, int y, status::HaveStatusInfo* info);  // status of a player or monster
    void drawMessageIDs(int x, int y);        // message IDs of the debug info page
};

extern DebugBattleInfo g_DebugBattleInfo;
