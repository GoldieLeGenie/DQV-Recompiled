#include "ov018/menu/BattleMenu.hpp"
#include "ov018/menu/BattleMenuDraw.hpp"
#include "ov018/menu/MenuTemplateBattle.hpp"
#include "ov000/btl/BattleMonsterMask.hpp"
#include "main/menu/MenuStatusInfo.hpp"

using menu::MenuStatusInfo;

THUMB void BattleMenu_AttackCancel::menuSetup()
{
    menuItem_.setup(menu::MenuItem::MENUITEM_TYPE_TOUCH_PAD_CANCEL, menu::MenuItem::CURSORTYPE_NONE);
}

THUMB void BattleMenu_AttackCancel::menuExecute()
{
    setupBattleFightCancel(&menuItem_);
}

THUMB void BattleMenu_AttackCancel::menuDraw()
{
    MenuStatusInfo::setMode(MenuStatusInfo::BATTLE_MODE);
    drawAttackCancelMenu();
}

THUMB void BattleMenu_AttackCancel::menuUpdate()
{
    MenuStatusInfo::setMode(MenuStatusInfo::BATTLE_MODE);
    menuItem_.execInput();
    int result = menuItem_.result_;
    if ((unsigned int)(result - menu::MenuItem::MENUITEM_RESULT_CANCEL) <= 1) {
        gBattleMenu_ACTIONMENU.open();
        gBattleMenu_ACTIONMENU.pageItem_.active_ = 0;
        btl::BattleMonsterMask::getSingleton()->select(-1);
        close();
        return;
    }
    if (result == menu::MenuItem::MENUITEM_RESULT_OK) {
        menuItem_.result_ = 0;
        menuItem_.lastresult_ = 0;
        decideAttack();
    }
}

THUMB void BattleMenu_AttackCancel::decideAttack()
{
    BattleMenuJudge::getSingleton()->setAttack(gBattleMenu_ATTACK.touchRect_[gBattleMenu_ATTACK.menuItem_.active_].group);
    BattleMenuJudge::getSingleton()->setNextPlayer();
    btl::BattleMonsterMask::getSingleton()->select(-1);
    redraw_ = 1;
    gBattleMenu_ATTACK.isDecided_ = 1;
    close();
}
