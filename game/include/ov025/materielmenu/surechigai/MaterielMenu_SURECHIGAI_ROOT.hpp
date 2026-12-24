#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"

// passing communication: root menu
struct MaterielMenu_SURECHIGAI_ROOT : menu::MenuBase {
    signed char mode_;                          // 0x1C
    int isFirstMessage_;                                 // 0x20  first message
    menu::MenuItem menuItem_;                   // 0x24
    CursorMoveGridLoop navigator_;           // 0x88

    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
    void onMessageOk();
    void onMessageCancel();
    void selectCommand();
};

extern MaterielMenu_SURECHIGAI_ROOT gMaterielMenu_SURECHIGAI_ROOT;
