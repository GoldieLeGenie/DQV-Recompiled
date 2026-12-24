#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"

// shop: choose the item (and quantity) to buy
struct MaterielMenu_SHOP_BUYMENU : menu::MenuBase {
    enum BUYMENU_MODE {
        MODE_SELECT = 0,
        MODE_NEXT = 1,
        MODE_RETURN = 2,
    };

    menu::MenuItem menuItem_;                   // 0x1C
    int bought_;                                 // 0x80
    char mode_;                                 // 0x84
    CursorMoveGridLoop navigator_;           // 0x88
#ifdef DQV_NATIVE
    // Category tabs of the list (L / R): rows_ are the shop indices shown.
    enum Filter {
        FILTER_ALL, FILTER_WEAPON, FILTER_ARMOR, FILTER_SHIELD, FILTER_HELMET, FILTER_ACCESSORY, FILTER_ITEM,
        FILTER_COUNT
    };
    int filter_ = 0;
    int rows_[6] = {};
    int rowCount_ = 0;
    int tabs_[FILTER_COUNT] = {};
    int tabCount_ = 0;
    int tab_ = 0;
    int fresh_ = 0;                             // set by the shop's root menu when it opens this one
    void buildRows();
    void buildTabs();
    int rowOf(int item) const;
    int shopIndex() const;                      // the shop index of the chosen row
    void drawList();
#endif

    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
    void checkBuy();
    void changeQuantity(bool add);
};

extern MaterielMenu_SHOP_BUYMENU gMaterielMenu_SHOP_BUYMENU;
