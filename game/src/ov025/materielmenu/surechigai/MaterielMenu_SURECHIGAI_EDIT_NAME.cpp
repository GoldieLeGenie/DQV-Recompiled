#pragma ipa file
#include "ov025/materielmenu/surechigai/MaterielMenu_SURECHIGAI_EDIT_NAME.hpp"
#include "ov025/materielmenu/surechigai/MaterielMenu_SURECHIGAI_PRODUCT.hpp"
#include "ov025/materielmenu/surechigai/MaterielMenu_SURECHIGAI_SELECT_OBJECT.hpp"
#include "ov019/materielmenu/MaterielMenu_WINDOW_MANAGER.hpp"
#include "ov019/materielmenu/MaterielMenuWindowDraw.hpp"
#include "main/cmn/CommonPartyInfo.hpp"
#include "main/cmn/TalkSoundManager.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/leveldata/SurechigaiData.hpp"
#include "main/menu/MaterielMenu_NameEdit.hpp"
#include "main/menu/MenuStatusInfo.hpp"
#include "main/menu/TownMenu_MESSAGE.hpp"
#include "main/menu/UiMsg.hpp"
#include "main/status/MenuStatus.hpp"
#include "main/status/MuseumStatus.hpp"
#include "main/text/TextAPI.hpp"

using menu::MenuStatusInfo;

DQV_OUTLINE void MaterielMenu_SURECHIGAI_EDIT_NAME::menuExecute()
{
}

inline dq5::level::SurechigaiData* dq5::level::SurechigaiData::getRecord(int index)
{
    return (SurechigaiData*)binary_.getRecord(index, addr_, filename_, loadSwitch_);
}

THUMB void MaterielMenu_SURECHIGAI_EDIT_NAME::menuSetup()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    status::g_Menu.drawFlag_ = 0;
    isForScript_ = MaterielMenu_WINDOW_MANAGER::getSingleton()->editMessageForScript_;
    icon_ = dq5::level::SurechigaiData::getRecord(status::g_MuseumStatus.playerTaishi_.objectId_)->cgicon;
    for (int i = 0; i < 0x88; i++) {
        messageBackup_[i] = 0;
    }
    isError_ = 0;
    mode_ = 0;
    gMaterielMenu_NameEdit.open();
    gMaterielMenu_NameEdit.clearName();
    if (editMode_ == 0) {
        gMaterielMenu_NameEdit.setTaishiNameMode();
        gMaterielMenu_NameEdit.setDefaultName(status::g_MuseumStatus.playerTaishi_.taishiName_);
        return;
    }
    gMaterielMenu_NameEdit.setMessageMode();
    gMaterielMenu_NameEdit.setDefaultName(status::g_MuseumStatus.playerTaishi_.message_);
    dss::strcpy_s(messageBackup_, 0x88, status::g_MuseumStatus.playerTaishi_.message_);
}

THUMB void MaterielMenu_SURECHIGAI_EDIT_NAME::menuDraw()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (isError_ == 0) {
        drawTagModeNameEditScreen(gTownMenu_MESSAGE.isOpen(), editMode_, icon_);
    }
}

THUMB void MaterielMenu_SURECHIGAI_EDIT_NAME::menuUpdate()
{
    MenuStatusInfo::setMode(MenuStatusInfo::PLAYER_MODE);
    if (gTownMenu_MESSAGE.isOpen() == true) {
        int stat = gTownMenu_MESSAGE.stat_;
        if (stat == MENUBASE_STAT_OK) {
            gTownMenu_MESSAGE.close();
            onMessageOk();
        } else if (stat == MENUBASE_STAT_CANCEL) {
            gTownMenu_MESSAGE.close();
            onMessageCancel();
        }
        isError_ = 0;
        return;
    }
    switch (MaterielMenu_NameEdit::status_) {
        case MaterielMenu_NameEdit::ERROR_S:
            isError_ = 1;
            if (isForScript_ == 1) {
                gTownMenu_MESSAGE.openMessageForMENU();
                gTownMenu_MESSAGE.addMessage(0xcc5b4);
                return;
            }
            cmn::g_talkSound.setOrderMessage(0x30);
            cmn::g_talkSound.setMessageSound(1, -1);
            gTownMenu_MESSAGE.openMessageForTALK();
            if (editMode_ == 0) {
                gTownMenu_MESSAGE.addMessage(0xcc5ab);
            } else {
                gTownMenu_MESSAGE.addMessage(0xcc5b4);
            }
            ui_MsgSndSet(cmn::g_talkSound.getCharacterVoice(cmn::g_cmnPartyInfo.ctrlID_));
            return;
        case MaterielMenu_NameEdit::COMPLETE:
            if (editMode_ == 0) {
                status::g_MuseumStatus.playerTaishi_.setTaishiName(gMaterielMenu_NameEdit.getNameUTF8());
                close();
                gMaterielMenu_SURECHIGAI_PRODUCT.open();
                if (isForScript_ == 0 && MaterielMenu_WINDOW_MANAGER::getSingleton()->menuType_ != MaterielMenu_WINDOW_MANAGER::MENU_SURECHIGAI_MAKE_TAISHI) {
                    gMaterielMenu_SURECHIGAI_PRODUCT.isCancelEnable_ = 1;
                }
            } else if (editMode_ == 1) {
                status::g_MuseumStatus.playerTaishi_.setTaishiMessage(gMaterielMenu_NameEdit.getNameUTF8());
                TextAPI::setUserString(0, status::g_MuseumStatus.playerTaishi_.taishiName_);
                TextAPI::setMACRO0(0x8f, 0xd0000000, 0);
                if (isForScript_ == 1) {
                    gTownMenu_MESSAGE.openMessageForMENU();
                    gTownMenu_MESSAGE.addMessage(0xcc5cd);
                } else {
                    gTownMenu_MESSAGE.openMessageForTALK();
                    gTownMenu_MESSAGE.addMessage(0xcc5b6);
                }
                gTownMenu_MESSAGE.setYesNo();
                mode_ = 6;
            }
            break;
        case MaterielMenu_NameEdit::CANCEL:
            if (isForScript_ == 1) {
                gTownMenu_MESSAGE.openMessageForMENU();
                TextAPI::setUserString(0, status::g_MuseumStatus.playerTaishi_.taishiName_);
                TextAPI::setMACRO0(0x8f, 0xd0000000, 0);
                gTownMenu_MESSAGE.addMessage(0xcc5d0);
                editMode_ = 2;
                mode_ = 9;
                return;
            }
            gTownMenu_MESSAGE.openMessageForTALK();
            gTownMenu_MESSAGE.addMessage(0xcc5b1);
            editMode_ = 0;
            mode_ = 2;
            break;
        case MaterielMenu_NameEdit::EDIT_INIT:
        case MaterielMenu_NameEdit::EXEC:
            break;
    }
}

THUMB void MaterielMenu_SURECHIGAI_EDIT_NAME::onMessageOk()
{
    switch (mode_) {
        case 0:
            gMaterielMenu_NameEdit.open();
            gMaterielMenu_NameEdit.clearName();
            if (editMode_ == 0) {
                gMaterielMenu_NameEdit.setTaishiNameMode();
                gMaterielMenu_NameEdit.setDefaultName(status::g_MuseumStatus.playerTaishi_.taishiName_);
                return;
            }
            gMaterielMenu_NameEdit.setMessageMode();
            status::g_MuseumStatus.playerTaishi_.setTaishiMessage(messageBackup_);
            gMaterielMenu_NameEdit.setDefaultName(status::g_MuseumStatus.playerTaishi_.message_);
            break;
        case 2:
            status::g_MuseumStatus.recoveryTaishi();
            close();
            gMaterielMenu_SURECHIGAI_SELECT_OBJECT.open();
            if (isForScript_ == 0 && MaterielMenu_WINDOW_MANAGER::getSingleton()->menuType_ != MaterielMenu_WINDOW_MANAGER::MENU_SURECHIGAI_MAKE_TAISHI) {
                gMaterielMenu_SURECHIGAI_SELECT_OBJECT.isCancelEnable_ = 1;
            }
            break;
        case 6:
            if (isForScript_ == 1) {
                TextAPI::setUserString(0, status::g_MuseumStatus.playerTaishi_.taishiName_);
                TextAPI::setMACRO0(0x8f, 0xd0000000, 0);
                gTownMenu_MESSAGE.openMessageForMENU();
                gTownMenu_MESSAGE.addMessage(0xcc5ce);
            } else {
                gTownMenu_MESSAGE.openMessageForTALK();
                gTownMenu_MESSAGE.addMessage(0xcc5b7);
                status::g_MuseumStatus.playerTaishi_.isTaishi_ = 1;
            }
            editMode_ = 2;
            mode_ = 9;
            break;
        case 9:
            MaterielMenu_WINDOW_MANAGER::getSingleton()->changeTaishi_ = isForScript_ == 0 ? 1 : 0;
            MaterielMenu_WINDOW_MANAGER::getSingleton()->closeMaterielWindow();
            break;
    }
}

THUMB void MaterielMenu_SURECHIGAI_EDIT_NAME::onMessageCancel()
{
    if (mode_ == 6) {
        if (isForScript_ == 1) {
            gTownMenu_MESSAGE.openMessageForMENU();
            gTownMenu_MESSAGE.addMessage(0xcc5c8);
        } else {
            gTownMenu_MESSAGE.openMessageForTALK();
            gTownMenu_MESSAGE.addMessage(0xcc5ba);
        }
        mode_ = 0;
    }
}
