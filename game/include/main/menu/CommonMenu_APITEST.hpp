#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"

struct CommonMenu_APITEST : menu::MenuBase {
    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
};

extern CommonMenu_APITEST gCommonMenuAPITest;
