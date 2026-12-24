#include "ov027/materielmenu/shop/MaterielMenu_SHOP_SELLQUANTITY.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_MANAGER.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_VALUE.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_SELLSACK.hpp"
#include "ov019/materielmenu/MaterielMenuPlayerControl.hpp"
#include "ov019/materielmenu/MenuTemplate_materiel.hpp"
#include "ov019/materielmenu/MaterielMenuWindowDraw.hpp"
#include "main/menu/MenuStatusInfo.hpp"
#include "main/menu/TownMenu_MESSAGE.hpp"
#include "main/menu/MenuTemplate.hpp"
#include "main/text/TextAPI.hpp"

using menu::MenuStatusInfo;

THUMB void MaterielMenu_SHOP_SELLQUANTITY::menuSetup()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    menuItem_.setup(menu::MenuItem::MENUITEM_TYPE_TOUCH_PAD_CANCEL, menu::MenuItem::CURSORTYPE_ACTIVE);
    menuItem_.active_ = 0;
    navigator_.setupBase();
    quantity_ = 1;
    isMessageShown_ = 0;
    int active = menu::MaterielMenuPlayerControl::getSingleton()->activeItem_;
    TextAPI::setMACRO0(10, 0x40000000, MenuStatusInfo::getFukuroItemID(active, menu::MaterielMenuPlayerControl::getSingleton()->activeItemPage_));
    gTownMenu_MESSAGE.openMessageForTALK();
    gTownMenu_MESSAGE.addMessageNOWAIT(MaterielMenu_SHOP_MESSAGE_MANAGER::getSingleton()->sellHowMany());
    gTownMenu_MESSAGE.addMessageWAITKEY();
}

THUMB void MaterielMenu_SHOP_SELLQUANTITY::menuExecute()
{
    menu::MenuTemplate_materiel::shopSellQuantity(&menuItem_, menuItem_.active_);
}

THUMB void MaterielMenu_SHOP_SELLQUANTITY::menuDraw()
{
    if (gTownMenu_MESSAGE.isMessageWAITPROG() == true) {
        MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
        drawShopSellQuantityScreen(quantity_);
        menuItem_.drawActive();
    }
}

THUMB void MaterielMenu_SHOP_SELLQUANTITY::menuUpdate()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (gTownMenu_MESSAGE.isOpen() == true) {
        if (gTownMenu_MESSAGE.isMessageWAITPROG() == true) {
            if (isMessageShown_ == 0) {
                redraw_ = 1;
                isMessageShown_ = 1;
                return;
            }
            navigator_.setup(1, 1, 1);
            int result = MenuUpdate_Assist::menuSelect(menuItem_, navigator_);
            if (result != 0) {
                if (result == 3) {
                    int mes[2] = {0, 0};
                    for (int i = 0; i < 2; i++) {
                        mes[i] = 0;
                    }
                    gTownMenu_MESSAGE.clearMessageWAITPROG();
                    close();
                    MaterielMenu_SHOP_MESSAGE_MANAGER::getSingleton()->celectNo(false, mes);
                    gTownMenu_MESSAGE.openMessageForTALK();
                    gTownMenu_MESSAGE.addMessage(mes[0], mes[1]);
                    gTownMenu_MESSAGE.setMessageLastCursor(true);
                    gMaterielMenu_SHOP_SELLSACK.open();
                }
                if (result == 2) {
                    gTownMenu_MESSAGE.clearMessageWAITPROG();
                    MaterielMenu_SHOP_MANAGER::getSingleton()->setSellQuantity(quantity_);
                    close();
                    int active = menu::MaterielMenuPlayerControl::getSingleton()->activeItem_;
                    MenuStatusInfo::getFukuroItemID(active, menu::MaterielMenuPlayerControl::getSingleton()->activeItemPage_);
                    gMaterielMenu_SHOP_VALUE.open();
                }
                if (result == 7) {
                    changeQuantity(true);
                }
                if (result == 6) {
                    changeQuantity(false);
                }
                redraw_ = 1;
            }
            return;
        }
        int stat = gTownMenu_MESSAGE.stat_;
        if (stat == MENUBASE_STAT_OK || stat == MENUBASE_STAT_CANCEL) {
            gTownMenu_MESSAGE.close();
        }
    }
}

THUMB void MaterielMenu_SHOP_SELLQUANTITY::changeQuantity(bool add)
{
    menu::MaterielMenuPlayerControl* control = menu::MaterielMenuPlayerControl::getSingleton();
    int count = MenuStatusInfo::getFukuroItemCount(control->activeItem_ + control->activeItemPage_ * 6);
    if (add == true) {
        quantity_++;
        if (quantity_ > count) {
            quantity_ = 1;
        }
        return;
    }
    quantity_--;
    if (quantity_ < 1) {
        quantity_ = count;
    }
}
