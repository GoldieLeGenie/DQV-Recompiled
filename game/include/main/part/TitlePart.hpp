#pragma once
#include <globaldefs.h>
#include "main/global/GlobalGamePart.hpp"
#include "main/global/BuildDate.hpp"

// Part select screen (all its functions are empty)
struct TitlePart : args::GamePart {
    int unused_04;                                 // 0x04
    int unused_08;                                 // 0x08
    BuildDate buildDate_;                    // 0x0C

    virtual void initialize();
    virtual void terminate();
    virtual void onExecutePart();
    virtual void onDrawPart();
    virtual void onWindowPart();
    virtual void onDebugPart();
};

extern TitlePart g_TitlePart;
