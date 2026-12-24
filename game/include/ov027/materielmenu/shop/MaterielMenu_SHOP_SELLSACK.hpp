#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"

// shop: choose the sack item to sell
struct MaterielMenu_SHOP_SELLSACK : menu::MenuBase {
    menu::MenuItem menuItem_;               // 0x1C
    CursorMoveGridLoop navigator_;       // 0x80

    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
    void selectSellItem();
};

extern MaterielMenu_SHOP_SELLSACK gMaterielMenu_SHOP_SELLSACK;
