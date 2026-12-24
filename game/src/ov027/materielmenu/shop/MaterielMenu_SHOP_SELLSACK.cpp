#include "ov027/materielmenu/shop/MaterielMenu_SHOP_SELLSACK.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_MANAGER.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_VALUE.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_WHO_SELL.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_SELLQUANTITY.hpp"
#include "ov019/materielmenu/MaterielMenuPlayerControl.hpp"
#include "ov019/materielmenu/MaterielMenuWindowDraw.hpp"
#include "main/menu/MenuStatusInfo.hpp"
#include "main/menu/TownMenu_MESSAGE.hpp"
#include "main/menu/MenuTemplate.hpp"
#include "main/status/UseItem.hpp"

using menu::MenuStatusInfo;

inline void menu::MenuPlayerControl::setActiveItem(short item)
{
    activeItem_ = item;
}

inline void menu::MaterielMenuPlayerControl::setActiveItemPage(int active)
{
    activeItemPage_ = active;
}

THUMB void MaterielMenu_SHOP_SELLSACK::menuSetup()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    menuItem_.setup(menu::MenuItem::MENUITEM_TYPE_TOUCH_PAD_CANCEL, menu::MenuItem::CURSORTYPE_ACTIVE);
    menuItem_.active_ = 0;
    navigator_.setupBase();
    navigator_.setup(2, 3, MenuStatusInfo::getFukuroItemCount());
    navigator_.setPageNo(0);
    int count = MenuStatusInfo::getFukuroItemCount();
    menu::MaterielMenuPlayerControl* control = menu::MaterielMenuPlayerControl::getSingleton();
    int index = control->activeItem_ + control->activeItemPage_ * 6;
    int active = menu::MaterielMenuPlayerControl::getSingleton()->activeItem_;
    int page = menu::MaterielMenuPlayerControl::getSingleton()->activeItemPage_;
    while (index >= count) {
        active--;
        if (active < 0) {
            active = 0;
            page--;
            if (page < 0) {
                page = 0;
            }
        }
        index = active + page * 6;
        if (index == 0) {
            break;
        }
    }
    menuItem_.active_ = active;
    navigator_.setPageNo(page);
    menu::MaterielMenuPlayerControl::getSingleton()->setActiveItem(active);
    menu::MaterielMenuPlayerControl::getSingleton()->setActiveItemPage(page);
}

THUMB void MaterielMenu_SHOP_SELLSACK::menuExecute()
{
    setupItemIcon32Layout2x3(&menuItem_, navigator_.getCountInPage(), menuItem_.active_);
}

THUMB void MaterielMenu_SHOP_SELLSACK::menuDraw()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (gTownMenu_MESSAGE.isOpen()) {
        drawShopScreen();
        return;
    }
    drawShopSellSackScreen();
    menuItem_.drawActive();
}

THUMB void MaterielMenu_SHOP_SELLSACK::menuUpdate()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (gTownMenu_MESSAGE.isOpen() == true) {
        int stat = gTownMenu_MESSAGE.stat_;
        if (stat == MENUBASE_STAT_OK || stat == MENUBASE_STAT_CANCEL) {
            gTownMenu_MESSAGE.close();
        }
        return;
    }
    navigator_.setup(2, 3, MenuStatusInfo::getFukuroItemCount());
    int result = MenuUpdate_Assist::menuSelect(menuItem_, navigator_);
    if (result != 0) {
        menu::MaterielMenuPlayerControl::getSingleton()->setActiveItem(menuItem_.active_);
        menu::MaterielMenuPlayerControl::getSingleton()->setActiveItemPage(navigator_.getPageNo());
        if (result == 3) {
            close();
            gMaterielMenu_SHOP_WHO_SELL.open();
        }
        if (result == 2) {
            selectSellItem();
        }
        redraw_ = 1;
    }
}

THUMB void MaterielMenu_SHOP_SELLSACK::selectSellItem()
{
    int active = menuItem_.active_;
    int itemID = MenuStatusInfo::getFukuroItemID(active, navigator_.getPageNo());
    close();
    if (status::UseItem::getSellType(itemID) == status::UseItem::SELL_NG) {
        gMaterielMenu_SHOP_VALUE.open();
        return;
    }
    if (MenuStatusInfo::getFukuroItemCount(navigator_.getIndex(menuItem_.active_)) == 1) {
        MaterielMenu_SHOP_MANAGER::getSingleton()->setSellQuantity(1);
        gMaterielMenu_SHOP_VALUE.open();
        return;
    }
    gMaterielMenu_SHOP_SELLQUANTITY.open();
}
