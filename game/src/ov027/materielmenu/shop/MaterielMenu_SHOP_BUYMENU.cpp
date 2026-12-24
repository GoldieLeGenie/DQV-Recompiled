#include "ov027/materielmenu/shop/MaterielMenu_SHOP_BUYMENU.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_MANAGER.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_ROOT.hpp"
#include "ov027/materielmenu/shop/MaterielMenu_SHOP_WHOSE.hpp"
#include "ov019/materielmenu/MaterielMenuPlayerControl.hpp"
#include "ov019/materielmenu/MenuTemplate_materiel.hpp"
#include "ov019/materielmenu/MaterielMenuWindowDraw.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/menu/MenuStatusInfo.hpp"
#include "main/menu/TownMenu_MESSAGE.hpp"
#include "main/menu/MenuTemplate.hpp"
#include "main/status/UseItem.hpp"
#include "main/text/TextAPI.hpp"
#ifdef DQV_NATIVE
#include "ov019/materielmenu/SettingsPanel.hpp"
#include "ov019/materielmenu/MaterielMenuDrawParts.hpp"
#include "main/dss/Pad.hpp"
#include "main/menu/MenuPartsDraw.hpp"
#include "main/menu/MenuStatusDraw.hpp"
#include "main/status/GameStatus.hpp"
#include "main/dss/MainHeap.hpp"
#include "main/menu/MenuIconData.hpp"
#include "nitro/pad.h"
#include "HdPictures.hpp"
#endif

using menu::MenuStatusInfo;

inline void menu::MenuPlayerControl::setActiveItem(short item)
{
    activeItem_ = item;
}

#ifdef DQV_NATIVE
namespace {
bool filterMatch(int filter, int itemID)
{
    const int type = status::UseItem::getEquipItemType(itemID);
    switch (filter) {
        case MaterielMenu_SHOP_BUYMENU::FILTER_WEAPON:
            return type == ITEM_WEAPON;
        case MaterielMenu_SHOP_BUYMENU::FILTER_ARMOR:
            return type == ITEM_ARMOR;
        case MaterielMenu_SHOP_BUYMENU::FILTER_SHIELD:
            return type == ITEM_SHIELD;
        case MaterielMenu_SHOP_BUYMENU::FILTER_HELMET:
            return type == ITEM_HELMET;
        case MaterielMenu_SHOP_BUYMENU::FILTER_ACCESSORY:
            return type == ITEM_ACCESSORY;
        case MaterielMenu_SHOP_BUYMENU::FILTER_ITEM:
            return type > ITEM_ACCESSORY;
    }
    return true;
}

const char* filterName(int filter)
{
    static const char* const names[MaterielMenu_SHOP_BUYMENU::FILTER_COUNT][6] = {
        { "\xe3\x81\x99\xe3\x81\xb9\xe3\x81\xa6", "All", "Tout", "Alle", "Tutto", "Todo" },
        { "\xe3\x81\xb6\xe3\x81\x8d", "Weapons", "Armes", "Waffen", "Armi", "Armas" },
        { "\xe3\x82\x88\xe3\x82\x8d\xe3\x81\x84", "Armour", "Armures", "R\xc3\xbc""stungen", "Armature", "Armaduras" },
        { "\xe3\x81\x9f\xe3\x81\xa6", "Shields", "Boucliers", "Schilde", "Scudi", "Escudos" },
        { "\xe3\x81\x8b\xe3\x81\xb6\xe3\x81\xa8", "Helmets", "Casques", "Helme", "Elmi", "Cascos" },
        { "\xe3\x81\x9d\xe3\x81\x86\xe3\x81\x97\xe3\x82\x87\xe3\x81\x8f\xe3\x81\xb2\xe3\x82\x93", "Accessories", "Accessoires", "Accessoires", "Accessori", "Accesorios" },
        { "\xe3\x81\xa9\xe3\x81\x86\xe3\x81\x90", "Items", "Objets", "Gegenst\xc3\xa4""nde", "Oggetti", "Objetos" },
    };
    int language = status::g_Game.language_;
    if (language < 0 || language > 5) {
        language = 1;
    }
    return names[filter][language];
}
}

void MaterielMenu_SHOP_BUYMENU::buildRows()
{
    MaterielMenu_SHOP_MANAGER* manager = MaterielMenu_SHOP_MANAGER::getSingleton();
    const int count = manager->getSellItemCount();
    rowCount_ = 0;
    for (int i = 0; i < count && rowCount_ < 6; i++) {
        if (filter_ == FILTER_ALL || filterMatch(filter_, manager->getItem(i))) {
            rows_[rowCount_++] = i;
        }
    }
}

void MaterielMenu_SHOP_BUYMENU::buildTabs()
{
    // All, then the categories the shop sells; one tab only when it sells one.
    MaterielMenu_SHOP_MANAGER* manager = MaterielMenu_SHOP_MANAGER::getSingleton();
    tabCount_ = 0;
    tabs_[tabCount_++] = FILTER_ALL;
    for (int filter = FILTER_WEAPON; filter < FILTER_COUNT; filter++) {
        for (int i = 0; i < manager->getSellItemCount(); i++) {
            if (filterMatch(filter, manager->getItem(i))) {
                tabs_[tabCount_++] = filter;
                break;
            }
        }
    }
    if (tabCount_ == 2) {
        tabs_[0] = tabs_[1];
        tabCount_ = 1;
    }
}

int MaterielMenu_SHOP_BUYMENU::rowOf(int item) const
{
    for (int k = 0; k < rowCount_; k++) {
        if (rows_[k] == item) {
            return k;
        }
    }
    return -1;
}

int MaterielMenu_SHOP_BUYMENU::shopIndex() const
{
    const int row = menuItem_.active_;
    return row >= 0 && row < rowCount_ ? rows_[row] : 0;
}

void MaterielMenu_SHOP_BUYMENU::drawList()
{
    // As drawShopBuyScreen, with the category tabs above the list and each
    // item's icon left of its name.
    const char* names[FILTER_COUNT];
    for (int k = 0; k < tabCount_; k++) {
        names[k] = filterName(tabs_[k]);
    }
    drawTabs(names, tabCount_, tab_, 0, 0x100, drawMenuFrame);
    MenuParts parts[] = {
        { 0x0d, 0x08, (short)0xf000, 0, 0x20, 2, 0x78, 0xc },
        { 0x0d, 0x08, (short)0xf000, 1, 0x9c, 2, 8, 0xc },
        { 0x0f, 0x0b, (short)0xf000, 2, 0, 0, 8, 0xc },
        { 0x0f, 0x0a, (short)0xf000, 3, 0xa8, 2, 0x38, 0xc },
        { 0x0d, 0x0b, (short)0xf000, 4, 0, 0, 8, 0xc },
        { 0xff, 0x00, 0, 0, 0, 0, 0, 0 },
    };
    MaterielMenu_SHOP_MANAGER* manager = MaterielMenu_SHOP_MANAGER::getSingleton();
    for (int k = 0; k < rowCount_; k++) {
        const int i = rows_[k];
        const int itemID = manager->getItem(i);
        int param[5];
        param[0] = itemID + 0x40000000;
        param[1] = (int)"\xff\xfe\xa9\x24";
        param[2] = manager->getItemQuantity(i);
        param[3] = manager->getItemPriceSum(i);
        param[4] = (int)0xe0000071;
        const int y = menu::MenuTemplate_materiel::shopRowY(k);
        drawMenuParts(parts, param, 0xc, y, g_menuPartsColor[0]);
        // The item's icon at 16 x 16, drawn by the renderer at high resolution
        // (the icon layer is off in towns).
        void* icon = getMenuIconData(0xf0000000, itemID);
        if (icon != NULL && getUncompressedSize(icon) == 32 * 32) {
            unsigned char* picture = (unsigned char*)uncompressAlloc(icon);
            pc::placeHdPicture(1, gMenuDrawX + 0x18, gMenuDrawY + y - 0xc0, 16, 16,
                               std::span<const std::uint8_t>(picture, 32 * 32));
            dssFree(&g_MainHeap, picture);
        }
    }
    drawMenuFrame(0, 0x18, 0x100, 0x88, -1);
    drawShopItemKind();
    drawMoneyWindow(0x88, 0xa0, 0);
    const int itemID = manager->getItem(menu::MaterielMenuPlayerControl::getSingleton()->activeItem_);
    drawShopSackCount(itemID);
    if (status::UseItem::getEquipItemType(itemID) <= ITEM_ACCESSORY) {
        drawShopEquipCompare();
    } else {
        drawShopHeldCounts();
    }
}
#endif

THUMB void MaterielMenu_SHOP_BUYMENU::menuSetup()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    setCaptureOffset(-4, 0);
    menuItem_.setup(menu::MenuItem::MENUITEM_TYPE_TOUCH_PAD_CANCEL, menu::MenuItem::CURSORTYPE_ACTIVE);
    menuItem_.active_ = menu::MaterielMenuPlayerControl::getSingleton()->activeItem_;
    navigator_.setupBase();
    mode_ = MODE_SELECT;
#ifdef DQV_NATIVE
    buildTabs();
    if (fresh_) {
        // Coming from the shop's first menu: the first tab.
        fresh_ = 0;
        tab_ = 0;
    }
    if (tab_ >= tabCount_) {
        tab_ = 0;
    }
    filter_ = tabs_[tab_];
    buildRows();
    menu::MaterielMenuPlayerControl* control = menu::MaterielMenuPlayerControl::getSingleton();
    int row = rowOf(control->activeItem_);
    if (row < 0) {
        row = 0;
        control->setActiveItem(rows_[0]);
    }
    menuItem_.active_ = row;
#endif
}

THUMB void MaterielMenu_SHOP_BUYMENU::menuExecute()
{
#ifdef DQV_NATIVE
    menu::MenuTemplate_materiel::MATERIEL_CELECT_BUY_TABS(&menuItem_, menuItem_.active_, rowCount_);
    return;
#endif
    menu::MenuTemplate_materiel::MATERIEL_CELECT_BUY(&menuItem_, menuItem_.active_, MaterielMenu_SHOP_MANAGER::getSingleton()->getSellItemCount());
}

THUMB void MaterielMenu_SHOP_BUYMENU::menuDraw()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (gTownMenu_MESSAGE.isOpen() == true && mode_ != MODE_RETURN) {
        drawShopScreen();
        return;
    }
    if (mode_ != MODE_RETURN) {
#ifdef DQV_NATIVE
        drawList();
        menuItem_.drawActive();
        return;
#endif
        drawShopBuyScreen(0);
        menuItem_.drawActive();
    }
}

THUMB void MaterielMenu_SHOP_BUYMENU::menuUpdate()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (gTownMenu_MESSAGE.isOpen() == true) {
        int stat = gTownMenu_MESSAGE.stat_;
        if (stat == MENUBASE_STAT_OK || stat == MENUBASE_STAT_CANCEL) {
            gTownMenu_MESSAGE.close();
            if (mode_ == MODE_NEXT) {
                resetCaptureOffset();
                close();
                gMaterielMenu_SHOP_WHOSE.open();
            }
            if (mode_ == MODE_RETURN) {
                int mes[2] = {0, 0};
                for (int i = 0; i < 2; i++) {
                    mes[i] = 0;
                }
                MaterielMenu_SHOP_MESSAGE_MANAGER::getSingleton()->noMoney(mes);
                gTownMenu_MESSAGE.openMessageForTALK();
                gTownMenu_MESSAGE.addMessageNOWAIT(mes[1]);
                gTownMenu_MESSAGE.addMessageWAITKEY();
                close();
                gMaterielMenu_SHOP_ROOT.open();
                gMaterielMenu_SHOP_ROOT.mode_ = MaterielMenu_SHOP_ROOT::SHOP_MESWAIT;
            }
        }
        return;
    }
#ifdef DQV_NATIVE
    if (tabCount_ > 1 && (dss::g_Pad.edge() & (PAD_BUTTON_L | PAD_BUTTON_R))) {
        // L / R: the previous / next tab.
        tab_ = (tab_ + ((dss::g_Pad.edge() & PAD_BUTTON_R) ? 1 : tabCount_ - 1)) % tabCount_;
        filter_ = tabs_[tab_];
        buildRows();
        menuItem_.active_ = 0;
        menu::MaterielMenuPlayerControl::getSingleton()->setActiveItem(rows_[0]);
        redraw_ = 1;
        return;
    }
    navigator_.setup(1, 6, rowCount_);
    int active = shopIndex();
#else
    navigator_.setup(1, 6, MaterielMenu_SHOP_MANAGER::getSingleton()->getSellItemCount());
    int active = menuItem_.active_;
#endif
    int result = MenuUpdate_Assist::menuSelect(menuItem_, navigator_);
    if (result != 0) {
#ifdef DQV_NATIVE
        menu::MaterielMenuPlayerControl::getSingleton()->setActiveItem(shopIndex());
#else
        menu::MaterielMenuPlayerControl::getSingleton()->setActiveItem(menuItem_.active_);
#endif
        if (result == 3) {
            close();
            gTownMenu_MESSAGE.openMessageForTALK();
            gTownMenu_MESSAGE.addMessageNOWAIT(MaterielMenu_SHOP_MESSAGE_MANAGER::getSingleton()->cancel());
            gTownMenu_MESSAGE.addMessageWAITKEY();
            gMaterielMenu_SHOP_ROOT.open();
            gMaterielMenu_SHOP_ROOT.mode_ = MaterielMenu_SHOP_ROOT::SHOP_MESWAIT;
        }
        if (result == 2) {
            checkBuy();
        }
        else if (result == 6) {
            changeQuantity(false);
        }
        else if (result == 7) {
            changeQuantity(true);
        }
        else {
            MaterielMenu_SHOP_MANAGER::getSingleton()->setItemQuantity(active, 1);
        }
        redraw_ = 1;
    }
}

THUMB void MaterielMenu_SHOP_BUYMENU::checkBuy()
{
    MaterielMenu_SHOP_MANAGER* manager = MaterielMenu_SHOP_MANAGER::getSingleton();
    gTownMenu_MESSAGE.openMessageForTALK();
#ifdef DQV_NATIVE
    int active = shopIndex();
#else
    int active = menuItem_.active_;
#endif
    if (MenuStatusInfo::getGold() < manager->getItemPriceSum(active)) {
        int mes[2] = {0, 0};
        for (int i = 0; i < 2; i++) {
            mes[i] = 0;
        }
        MaterielMenu_SHOP_MESSAGE_MANAGER::getSingleton()->noMoney(mes);
        gTownMenu_MESSAGE.addMessage(mes[0]);
        gTownMenu_MESSAGE.setMessageLastCursor(true);
        mode_ = MODE_RETURN;
        return;
    }
    int plural = false;
    bool battleUse = false;
    int mes[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++) {
        mes[i] = 0;
    }
#ifdef DQV_NATIVE
    int index = shopIndex();
#else
    int index = menuItem_.active_;
#endif
    int itemID = manager->getItem(index);
    if (manager->getItemQuantity(index) > 1) {
        plural = true;
    }
    if (status::UseItem::isBattleUse(itemID) == true && status::UseItem::getEquipItemType(itemID) <= ITEM_ACCESSORY) {
        battleUse = true;
    }
    MaterielMenu_SHOP_MESSAGE_MANAGER::getSingleton()->buyItem(plural, battleUse, mes);
    TextAPI::setMACRO0(10, 0x40000000, itemID);
    TextAPI::setMACRO0(0x54, 0xf0000000, manager->getItemQuantity(index));
    if (mes[2] == 0) {
        gTownMenu_MESSAGE.addMessage(mes[0], mes[1]);
    }
    else {
        gTownMenu_MESSAGE.addMessage(mes[0], mes[1], mes[2]);
    }
    gTownMenu_MESSAGE.setMessageLastCursor(true);
    mode_ = MODE_NEXT;
}

THUMB void MaterielMenu_SHOP_BUYMENU::changeQuantity(bool add)
{
#ifdef DQV_NATIVE
    int active = shopIndex();
#else
    int active = menuItem_.active_;
#endif
    if (add == true) {
        MaterielMenu_SHOP_MANAGER::getSingleton()->addItem(active);
        return;
    }
    MaterielMenu_SHOP_MANAGER::getSingleton()->subItem(active);
}
