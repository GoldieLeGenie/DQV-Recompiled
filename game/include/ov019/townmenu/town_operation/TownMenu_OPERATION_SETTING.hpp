#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"
#include "main/menu/CursorMoveGridLoop.hpp"
#ifdef DQV_NATIVE
#include "ov019/materielmenu/SettingsPanel.hpp"
#endif

// town misc menu: settings (music volume, sound effect volume, battle speed)
struct TownMenu_OPERATION_SETTING : menu::MenuBase {
    unsigned char prevMode_;                    // 0x1C
    unsigned char mode_;                        // 0x1D  0: battle speed, 1: music volume, 2: sound effect volume
    menu::MenuItem bgmItem_;                    // 0x20
    menu::MenuItem seItem_;                     // 0x84
    menu::MenuItem battleItem_;                 // 0xE8
    CursorMoveGridLoop navigator_;           // 0x14C
#ifdef DQV_NATIVE
    // The PC version shows all its settings here instead (bgmItem_ is the cursor).
    SettingsPanel settings_;
#endif

    virtual void menuSetup();
    virtual void menuExecute();
    virtual void menuDraw();
    virtual void menuUpdate();
    void loadOptionValues();
    bool updateSettingItem(menu::MenuItem* menuItem, int mode);
    void drawSettingCursors();
};

extern TownMenu_OPERATION_SETTING gTownMenu_OPERATION_SETTING;
