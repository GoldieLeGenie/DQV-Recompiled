#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"
#include "main/menu/CursorMoveGridLoop.hpp"

// town item menu: selection of the character (or the bag) whose items are listed
struct TownMenuItemCharaSelect : menu::MenuBase {
    int fromMateriel_;                          // 0x1C  1: opened by a materiel menu window
    int isCloseMenu_;                                 // 0x20  close the town menu after the message
    unsigned char charaCount_;                  // 0x24
    menu::MenuItem menuItem_;                   // 0x28
    CursorMoveGridLoop navigator_;           // 0x8C

    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
    void selectFirstUnequippedItem();
};

extern TownMenuItemCharaSelect gTownMenuItemCharaSelect;
