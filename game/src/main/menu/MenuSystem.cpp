#include "main/menu/MenuSystem.hpp"
#include "main/menu/MenuIconData.hpp"
#include "main/menu/MenuPartsDraw.hpp"
#include "main/menu/MenuManager.hpp"

extern "C" THUMB void loadMenuSystem()
{
    loadMenuIconFiles();
}

extern "C" THUMB void initMenuSystem()
{
    initMenuMsgSystem();
    MenuManager::setup();
}

extern "C" THUMB void setupMenuSystem()
{
    setupMenuDisplays();
    initMenuBg();
}

extern "C" THUMB void terminateMenuSystem()
{
}

extern "C" THUMB void updateMenuSystem()
{
    updateMenuDisplays();
    updateMenuBg();
}

extern "C" THUMB void executeMenuSystem()
{
    MenuManager::execute();
    executeMenuDisplays();
    executeMenuBg();
}

extern "C" THUMB void drawMenuSystem()
{
    drawMenuDisplays();
    transferMenuBg();
}
