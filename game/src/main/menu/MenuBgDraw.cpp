#include "main/menu/MenuPartsDraw.hpp"
#ifdef DQV_NATIVE
#include "GameServices.hpp"
#endif
#include "main/dss/DisplayManager.hpp"
#include "main/menu/MenuDisplays.hpp"
#include "main/dss/BgText.hpp"
#include "main/dss/TextConvert.hpp"
#include "main/dss/VramRequest.hpp"
#include "main/menu/MenuDisplays.hpp"
#include "main/menu/MenuBg.hpp"
#include "main/menu/MenuSystem.hpp"
#include "main/menu/BattleMenu.hpp"
#include "main/menu/UiMsg.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/text/TextAPI.hpp"
#include "nitro/gx.h"
#include <string.h>

int gMenuBgDrawEnable;
int gMenuDrawX;
int gMenuDrawY;
CharBuffer* gMenuWindowChars;
ScreenBuffer* gMenuWindowScreen;
ScreenBuffer* gMenuBackScreen;

// HP gauge rows: 0-8 filled pixels, middle row and top/bottom rows, normal and low HP
static unsigned int s_gaugeOuter[9] = {0, 0x6, 0x66, 0x666, 0x6666, 0x66666, 0x666666, 0x6666666, 0x66666666};
static unsigned int s_gaugeInner[9] = {0, 0x5, 0x55, 0x555, 0x5555, 0x55555, 0x555555, 0x5555555, 0x55555555};
static unsigned int s_gaugeLowOuter[9] = {0, 0x8, 0x88, 0x888, 0x8888, 0x88888, 0x888888, 0x8888888, 0x88888888};
static unsigned int s_gaugeLowInner[9] = {0, 0x7, 0x77, 0x777, 0x7777, 0x77777, 0x777777, 0x7777777, 0x77777777};

THUMB void initMenuMsgSystem()
{
    ui_MsgSystemInit();
}

THUMB void setupMenuBgDraw(int redraw)
{
    MenuWindowBg* window = &gMenuBg.window_;
    gMenuWindowChars = window->getCharBuffer();
    gMenuWindowScreen = window->getScreenBuffer();
    gMenuBackScreen = gMenuBg.back_.getScreenBuffer();
    gMenuBgDrawEnable = redraw;
    if (redraw) {
        fillCharBuffer(gMenuWindowChars, 0);
        fillScreenBufferRect(gMenuWindowScreen, 0, 0, 32, 48, 0xf000);
        fillScreenBufferRect(gMenuBackScreen, 0, 0, 32, 48, 0xf000);
        gMenuBg.icon_.clearScreen();
        resetMenuDisplays();
    }
}

THUMB void setMenuDrawOffset(int x, int y)
{
    gMenuDrawX = x;
    gMenuDrawY = y;
}

THUMB void fillMenuBackRect(int x, int y, int w, int h, int palette)
{
    if (gMenuBgDrawEnable == 1) {
        fillWindowBackRect(gMenuBackScreen, x / 8, y / 8, w / 8, h / 8, palette);
    }
}

THUMB void drawMenuWindowBack(int x, int y, int w, int h, int palette)
{
    if (gMenuBgDrawEnable == 1) {
        drawWindowBack(gMenuBackScreen, x / 8, y / 8, w / 8, h / 8, palette);
    }
}

THUMB void drawMenuWindowBorder(int x, int y, int w, int h, int palette)
{
    if (gMenuBgDrawEnable == 1) {
        drawWindowBorder(gMenuWindowScreen, x / 8, y / 8, w / 8, h / 8, palette);
    }
}

THUMB void drawMenuObjFrame(int x, int y, int w, int h, int xlu)
{
    MenuFrameDisplay* frames = &gMenuDisplays.frames_;
    if (xlu) {
        frames->addRoundedFrame(x, y, w, h, 3, 15);
    } else {
        frames->addFrame(x, y, w, h, 3, 15);
    }
}

THUMB void drawMenuItemFrame(int x, int y, int w, int h, int priority, int flag)
{
    MenuFrameDisplay* frames = &gMenuDisplays.frames_;
    frames->addFrame(x, y, w, h, priority, flag ? 9 : 6);
}

THUMB void drawMenuIcon(int x, int y, int w, int h, int type, int index)
{
    if (isDisplayIconEnabled()) {
        gMenuBg.icon_.requestIcon(x / 8, y / 8, w, h, type, index);
    }
}

THUMB void drawMenuSystemTiles(int x, int y, int w, int h, int palette, int flip, int bank, int chr)
{
    if (gMenuBgDrawEnable == 1) {
        x /= 8;
        y /= 8;
        w /= 8;
        h /= 8;
        for (int j = 0; j < h; j++) {
            for (int i = 0; i < w; i++) {
                drawCharBufferSystemTile(gMenuWindowChars, x + i, y + j, flip, bank, chr);
            }
        }
        mapCharBufferToScreen(gMenuWindowScreen, x, y, w, h, palette);
    }
}

THUMB int drawMenuText(int x, int y, int w, int h, int palette, int color, int align, int font, int value, int wrap,
                           int autoReturn)
{
    char buf[0x200];
    char buf2[0x200];
    char work[0x400];
    char lines[0x400];
    if (gMenuBgDrawEnable == 1 && value != 0) {
        const char* text = (const char*)value;
        unsigned int type = value & 0xf0000000;
        unsigned int id = value;
        int msgId = value;
        id &= 0x0fffffff;
#ifdef DQV_NATIVE
        // Text parts take either a message ID or a string pointer, told apart on the DS by the
        // RAM address range: host pointers are recognized by their allocation instead.
        if (!pc::isGameTextPointer(static_cast<unsigned int>(value))) {
#else
        if (type != 0 || id < 0x00ffffff) {
#endif
            if (type == 0) {
                type = 0x10000000;
            }
            int ex = 0;
            if (type == 0x60000000 && TextAPI::isGermanMonsterException(id)) {
                ex = 2;
            }
            g_text_extractor.extract_text(buf, sizeof(buf), type, id, ex, 0);
            if (type == 0x40000000 || type == 0x60000000) {
                translateTextPrefix(g_letterCaseTable[0], g_letterCaseTable[1], buf2, sizeof(buf2), buf, 1);
                dss::strcpy_s(buf, sizeof(buf), buf2);
            }
            text = buf;
        } else {
            msgId = -1;
        }
        if (msgId == -1) {
            if (text[0] == '@') {
                convertSjisToUtf8(work, sizeof(work), text + 1);
                text = work;
            }
            if ((unsigned char)text[0] == 0xff && (unsigned char)text[1] == 0xfe) {
                convertUtf16ToUtf8(work, sizeof(work), text);
                text = work;
            }
        }
        int x8;
        int right = x + w;
        int bottom = y + h;
        x8 = x / 8;
        int y8 = y / 8;
        int right8 = right / 8 + (right % 8 ? 1 : 0);
        int bottom8 = bottom / 8 + (bottom % 8 ? 1 : 0);
        mapCharBufferToScreen(gMenuWindowScreen, x8, y8, right8 - x8, bottom8 - y8, palette);
        int size;
        if (font == 12) {
            size = 12;
        } else {
            size = 10;
        }
        if (autoReturn) {
            lines[0] = 0;
            ui_MsgWrapText(lines, text, w, 4, size);
            text = lines;
        }
        setBgTextFontSize(size);
        drawBgTextWrapped(NULL, 0, 0, 0, text, wrap);
        int width = getBgTextWidth();
        int offsetX = 0;
        int offsetY = 0;
        if (wrap && !strchr(text, ';') && !strchr(text, '$') && width > w) {
            Utf8Iterator src;
            src.setText(text);
            int breakPos = -1;
            int lineWidth = 0;
            int count = 0;
            if (src.getChar()) {
                unsigned short ch;
                do {
                    ch = src.getChar();
                    src.nextChar();
                    count++;
                    if (ch == ' ' || ch == '-' || ch == 0x3220) {
                        breakPos = count;
                    }
                    lineWidth += drawBgChar(NULL, 0, 0, 0, ch);
                    if (lineWidth > w) {
                        if (breakPos == -1) {
                            breakPos = count;
                        }
                        break;
                    }
                } while (ch != 0);
            }
            Utf8Iterator dst;
            dst.initBuffer(buf2, sizeof(buf2));
            src.pos_ = 0;
            for (int i = 0;; i++) {
                if (i == breakPos) {
                    dst.putChar(';');
                }
                int ch = src.getChar();
                src.nextChar();
                dst.putChar(ch);
                if (ch == 0) {
                    break;
                }
            }
            text = buf2;
            drawBgTextWrapped(NULL, 0, 0, 0, text, wrap);
            width = getBgTextWidth();
            offsetX = 0;
            offsetY = 0;
        }
        switch (align) {
        case 0:
            offsetX = 0;
            break;
        case 1:
            offsetX = (w - width) / 2;
            break;
        case 2:
            offsetX = w - width;
            break;
        }
        if (wrap && !dss::strchr(text, ';') && !dss::strchr(text, '$') && !dss::strchr(text, '\n')) {
            offsetY += font / 2 + 2;
        }
        setBgTextFontSize(size);
        int left = x + offsetX;
        if (left < 0 || y + offsetY < 0) {
            convertUtf8ToSjisWork(text);
        }
        drawBgTextWrapped(gMenuWindowChars, left, y + offsetY, color, text, wrap);
        return left + getBgTextWidth();
    }
}

THUMB int drawMenuNumber(int x, int y, int w, int h, int palette, int color, int align, int font, int value)
{
    char buf[0x400];
    char number[0x400];
    if (gMenuBgDrawEnable == 1) {
        dss::sprintf_s(buf, sizeof(buf), "%d", value);
        translateText(g_widthTable[0], g_widthTable[1], number, sizeof(number), buf);
        return drawMenuText(x, y, w, h, palette, color, align, font, (int)number, 0, 0);
    }
}

THUMB void drawMenuHpGauge(int x, int y, int percent)
{
    if (gMenuBgDrawEnable == 1) {
        if (percent <= 0) {
            percent = 0;
        } else if (percent <= 3) {
            percent = 3;
        }
        if (percent > 100) {
            percent = 100;
        }
        int length = percent * 48 / 100;
        int full = length / 8;
        int rest = length % 8;
        drawMenuSystemTiles(x, y, 8, 8, 15, 0, 0, 0x1e);
        drawMenuSystemTiles(x + 8, y, 48, 8, 15, 0, 0, 0x1f);
        drawMenuSystemTiles(x + 56, y, 8, 8, 15, 0, 0, 0x1d);
        unsigned int* outer;
        unsigned int* inner;
        if (percent >= 25) {
            outer = s_gaugeOuter;
        } else {
            outer = s_gaugeLowOuter;
        }
        if (percent >= 25) {
            inner = s_gaugeInner;
        } else {
            inner = s_gaugeLowInner;
        }
        for (int i = 0; i < 6; i++) {
            unsigned int* tile = (unsigned int*)getCharBufferTile(gMenuWindowChars, (x + 8) / 8, y / 8);
            int n = 0;
            if (i < full) {
                n = 8;
            }
            if (i == full) {
                n = rest;
            }
            tile[4] = outer[n];
            tile[5] = inner[n];
            tile[6] = outer[n];
            x += 8;
        }
    }
}

THUMB int setNamePlateText(int index, const char* text)
{
    return gMenuDisplays.texts_[index].setFramedText(10, text, 0, 0);
}

THUMB void showNamePlate(int index, int x, int y, int priority, int flag)
{
    MenuTextDisplay* plate = &gMenuDisplays.texts_[index];
    plate->setPosition(x, y);
    plate->priority_ = priority;
    plate->frame_ = 1;
    plate->palette_ = flag ? 15 : 14;
#ifdef DQV_NATIVE
    plate->letterPalette_ = -1;
#endif
    plate->setEnable(1);
}

#ifdef DQV_NATIVE
void setPlatePalette(int index, int palette)
{
    gMenuDisplays.texts_[index].letterPalette_ = palette;
}
#endif

THUMB void menu::BattleMenu_setHoppingNumber(int x, int y, int value, int delay)
{
    gMenuDisplays.hopping_.startNumber(x, y, value, delay);
}

extern "C" THUMB void setBgTextPaletteColor(int index, int r, int g, int b)
{
    getBgPaletteBuffer(0)->setColor(15, index, GX_RGB(r, g, b));
}
