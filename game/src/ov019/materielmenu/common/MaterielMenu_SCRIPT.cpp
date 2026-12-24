#pragma ipa file
#include "ov019/materielmenu/common/MaterielMenu_SCRIPT.hpp"
#include "main/menu/MenuStatusDraw.hpp"

DQV_OUTLINE void MaterielMenu_SCRIPT::menuSetup()
{
}

DQV_OUTLINE void MaterielMenu_SCRIPT::menuExecute()
{
}

DQV_OUTLINE void MaterielMenu_SCRIPT::menuUpdate()
{
}

THUMB void MaterielMenu_SCRIPT::menuDraw()
{
    if (drawMode_ == DRAW_GOLD) {
        drawMoneyWindow(-1, -1, 0);
    }
}
