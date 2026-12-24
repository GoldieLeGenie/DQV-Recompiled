#include "main/menu/CommonMenu_MESSAGE.hpp"
#include "main/debug/DebugInfo.hpp"
#include "main/text/TextAPI.hpp"

THUMB void CommonMenu_MESSAGE::menuSetup()
{
    gDebugInfo.clearMessageIDs();
}

THUMB void CommonMenu_MESSAGE::menuExecute()
{
}

THUMB void CommonMenu_MESSAGE::menuDraw()
{
}

THUMB void CommonMenu_MESSAGE::menuUpdate()
{
    startNextMessage();
}

THUMB void CommonMenu_MESSAGE::startNextMessage()
{
    if (messageId_ != 0) {
        return;
    }
    for (int i = 0; i < 8; i++) {
        if (messageQueue_[i] != 0) {
            messageId_ = messageQueue_[i];
            messageQueue_[i] = 0;
            lineCount_ = TextAPI::splitMessage(messageId_, text_[0], text_[1], text_[2], text_[3], NULL, NULL, NULL, NULL);
            unused_448 = 0;
            unused_44c = 0;
            return;
        }
    }
    stat_ = MENUBASE_STAT_OK;
}
