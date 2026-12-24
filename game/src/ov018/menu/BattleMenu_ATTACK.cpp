#include "ov018/menu/BattleMenu.hpp"
#include "ov018/menu/BattleMonsterNamePlate.hpp"
#include "ov018/menu/BattleMenuDraw.hpp"
#include "ov018/menu/MenuTemplateBattle.hpp"
#include "ov000/btl/BattleMonsterMask.hpp"
#include "main/menu/MenuStatusInfo.hpp"
#include "main/menu/MenuUpdateAssist.hpp"

using menu::MenuStatusInfo;

inline void BattleMenuPlayerControl::setTargetChara(int target) { targetChara_ = target; }

THUMB void BattleMenu_ATTACK::menuSetup()
{
    MenuStatusInfo::setMode(MenuStatusInfo::BATTLE_MODE);
    enemyMaxNum_ = 0;
    monsterMask_ = 0;
    prevActive_ = 0;
    menuItem_.setup(menu::MenuItem::MENUITEM_TYPE_TOUCH_PAD, menu::MenuItem::CURSORTYPE_NONE);
    cancelItem_.setup(menu::MenuItem::MENUITEM_TYPE_TOUCH_CANCEL, menu::MenuItem::CURSORTYPE_NONE);
    menuItem_.active_ = 0;
    menuItem_.enableSE_ = 0;
    cancelItem_.enableSE_ = 0;
    enemyMaxNum_ = BattleMenuJudge::getSingleton()->getMonsterTouchRect(touchRect_);
    for (int i = 0; i < enemyMaxNum_; i++) {
        if (touchRect_[i].group == BattleMenuPlayerControl::getSingleton()->getTargetGroup()) {
            menuItem_.active_ = i;
            break;
        }
    }
    BattleMenuPlayerControl::getSingleton()->setTargetChara(touchRect_[menuItem_.active_].group);
    BattleMenuPlayerControl::getSingleton()->setTargetGroup(touchRect_[menuItem_.active_].group);
    isSelecting_ = 1;
    isDecided_ = 0;
}

THUMB void BattleMenu_ATTACK::menuExecute()
{
    if (isDecided_ == 0) {
        btl::BattleMonsterMask::getSingleton()->execute();
        enemyMaxNum_ = BattleMenuJudge::getSingleton()->getMonsterTouchRect(touchRect_);
        setupBattleEnemyIcons(&menuItem_, menuItem_.active_, touchRect_, enemyMaxNum_);
        setupBattleCancel(&cancelItem_);
        if (isSelecting_ == 1) {
            btl::BattleMonsterMask::getSingleton()->select(touchRect_[menuItem_.active_].group);
        } else {
            btl::BattleMonsterMask::getSingleton()->select(-1);
        }
    }
}

THUMB void BattleMenu_ATTACK::menuDraw()
{
    if (isDecided_ == 0) {
        MenuStatusInfo::setMode(MenuStatusInfo::BATTLE_MODE);
        drawAttackTargetMenu(touchRect_[menuItem_.active_].group);
    }
}

THUMB void BattleMenu_ATTACK::menuUpdate()
{
    if (isDecided_ != 0) {
        close();
        return;
    }
    MenuStatusInfo::setMode(MenuStatusInfo::BATTLE_MODE);
    monsterMask_ = touchRect_[menuItem_.active_].group;
    prevActive_ = menuItem_.active_;
    if (cancelUpdate()) {
        targetUpdate();
    }
}

THUMB void BattleMenu_ATTACK::selectNextGroup(int index)
{
    while (index != prevActive_) {
        if (index == enemyMaxNum_) {
            index = 0;
            continue;
        }
        if (monsterMask_ != touchRect_[index].group) {
            menuItem_.active_ = index;
            return;
        }
        index++;
    }
}

THUMB void BattleMenu_ATTACK::selectPrevGroup(int index)
{
    while (index != prevActive_) {
        if (index == -1) {
            index = enemyMaxNum_ - 1;
            continue;
        }
        if (monsterMask_ != touchRect_[index].group) {
            menuItem_.active_ = index;
            return;
        }
        index--;
    }
}

THUMB void BattleMenu_ATTACK::targetUpdate()
{
    menuItem_.execInput();
    switch (menuItem_.result_) {
    case menu::MenuItem::MENUITEM_RESULT_CHANGE:
        redraw_ = 1;
        if (monsterMask_ == touchRect_[menuItem_.active_].group) {
            if (prevActive_ < menuItem_.active_) {
                selectNextGroup(menuItem_.active_);
            } else {
                selectPrevGroup(menuItem_.active_);
            }
        }
        break;
    case menu::MenuItem::MENUITEM_RESULT_OK:
        redraw_ = 1;
        break;
    case menu::MenuItem::MENUITEM_RESULT_UP:
    case menu::MenuItem::MENUITEM_RESULT_LEFT:
        redraw_ = 1;
        selectPrevGroup(enemyMaxNum_ - 1);
        break;
    case menu::MenuItem::MENUITEM_RESULT_DOWN:
    case menu::MenuItem::MENUITEM_RESULT_RIGHT:
        redraw_ = 1;
        selectNextGroup(0);
        break;
    }
    menuItem_.result_ = 0;
    menuItem_.lastresult_ = 0;
    BattleMonsterNamePlate::getSingleton().maxPriority(touchRect_[menuItem_.active_].group);
    BattleMenuPlayerControl::getSingleton()->setTargetChara(touchRect_[menuItem_.active_].group);
    BattleMenuPlayerControl::getSingleton()->setTargetGroup(touchRect_[menuItem_.active_].group);
}

THUMB bool BattleMenu_ATTACK::cancelUpdate()
{
    if (MenuUpdate_Assist::isCancel(cancelItem_)) {
        isSelecting_ = 0;
        close();
        return false;
    }
    return true;
}
