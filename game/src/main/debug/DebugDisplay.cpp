#include "main/debug/DebugDisplay.hpp"
#include "main/debug/BattleTest.hpp"
#include "main/debug/DebugBattleInfo.hpp"
#include "main/debug/DebugInfo.hpp"
#include "main/dss/DssCore.hpp"
#include "main/dss/ArrayWarning.hpp"
#include "main/global/GlobalSystem.hpp"
#include "main/menu/MenuManager.hpp"
#include "main/menu/MenuBg.hpp"
#include <stdio.h>

static int s_messageTime;
static int s_arrayWarningCount;
static DebugDisplay* s_display[3];
static char s_message[0x24];

THUMB void debugConsolePrintf(int x, int y, const char* fmt, ...)
{
    char buf[0x80];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x80, fmt, args);
    g_DebugConsole.print(x, y, buf);
}

THUMB void debugPrint(int x, int y, const char* str)
{
    if (!MenuManager::isRequesting()) {
        g_DebugConsole.print(x, y, str);
    }
}

THUMB void drawDebugBox(int x, int y, int w, int h)
{
    if (!MenuManager::isRequesting()) {
        fillWindowBackRect(gMenuBg.back_.getScreenBuffer(), x, y, w, h, 0xf);
    }
}

THUMB void drawDebugWindow(int x, int y, int w, int h)
{
    if (!MenuManager::isRequesting()) {
        drawWindowBorder(gMenuBg.window_.getScreenBuffer(), x - 1, y - 1, w + 2, h + 2, 0xf);
        drawWindowBack(gMenuBg.back_.getScreenBuffer(), x - 1, y - 1, w + 2, h + 2, 0xf);
    }
}

THUMB void initDebugDisplay()
{
    s_display[0] = NULL;
    s_display[1] = &g_DebugBattleInfo;
    s_display[2] = &gDebugInfo;
    DebugDisplay* display = s_display[getDebugDisplaySlot()];
    if (display != NULL) {
        display->initialize();
    }
    g_DebugConsole.clear();
}

THUMB void updateDebugDisplay()
{
    DebugDisplay* display = s_display[getDebugDisplaySlot()];
    if (display != NULL) {
        display->draw();
    }
    g_BattleTest.update();
    DebugTask* task = &g_MapPerfCheck;
    task->update();
    task = &g_ShopMapCheck;
    task->update();
    task = &g_DebugTurnTask;
    task->update();
    if (s_arrayWarningCount != getArrayErrorCount()) {
        s_arrayWarningCount = getArrayErrorCount();
        gDebugInfo.setShowArrayWarning(1);
    }
    if (s_messageTime != 0) {
        if (s_messageTime & 1) {
            g_DebugConsole.print(0, 0x18, s_message);
        }
        s_messageTime--;
    }
}

THUMB int getDebugDisplaySlot()
{
    switch (gGlobalSystem.getCurrentPart()) {
    case 4:
        return 2;
    case 6:
        return 2;
    case 5:
        return 1;
    }
    return 0;
}
