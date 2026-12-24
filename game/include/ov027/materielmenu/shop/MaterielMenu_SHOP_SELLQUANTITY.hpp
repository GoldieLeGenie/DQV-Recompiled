#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"

// shop: choose how many of a sack item to sell
struct MaterielMenu_SHOP_SELLQUANTITY : menu::MenuBase {
    int isMessageShown_;                             // 0x1C
    char quantity_;                         // 0x20
    menu::MenuItem menuItem_;               // 0x24
    CursorMoveGridLoop navigator_;       // 0x88

    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
    void changeQuantity(bool add);
};

extern MaterielMenu_SHOP_SELLQUANTITY gMaterielMenu_SHOP_SELLQUANTITY;
