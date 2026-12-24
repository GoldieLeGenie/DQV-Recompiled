#pragma once
#include <globaldefs.h>
#include "main/menu/MenuBase.hpp"
#include "main/dss/BgBuffer.hpp"

extern int gMenuDrawX;                       // origin of the parts
extern int gMenuDrawY;
extern int gMenuBgDrawEnable;                       // 1: sub screen BGs set up
extern ScreenBuffer* gMenuBackScreen;          // back BG screen
extern ScreenBuffer* gMenuWindowScreen;          // window BG screen
extern CharBuffer* gMenuWindowChars;            // window BG characters

// Menu parts drawn on the sub screen BGs (window frames, tiles, texts, numbers, gauges, icons, faces, arrows)
void setMenuDrawOffset(int x, int y);            // origin of the parts
void setupMenuBgDraw(int redraw);              // begin drawing the sub screen BGs
void drawMenuItemFrame(int x, int y, int w, int h, int priority, int flag);  // frame on gMenuDisplays.frames_
int setNamePlateText(int index, const char* text);  // name plate width
void showNamePlate(int index, int x, int y, int priority, int flag);  // show a name plate
#ifdef DQV_NATIVE
void setPlatePalette(int index, int palette);  // the name plate letters' OBJ palette
#endif
void drawMenuPartsPlain(MenuParts* parts, int* param);
void drawMenuPartsAt(MenuParts* parts, int* param, int x, int y);
void drawMenuPartsColored(MenuParts* parts, int* param, int color);
void drawMenuParts(MenuParts* parts, int* param, int x, int y, int color);
void drawMenuPartAt(MenuParts* part, int* param, int x, int y);
void drawMenuPart(MenuParts* part, int* param, int x, int y, int defaultColor);
extern "C" void setBgTextPaletteColor(int index, int r, int g, int b);  // set a color of the sub screen BG palette 15
void initMenuMsgSystem();                        // ui_MsgSystemInit
void fillMenuBackRect(int x, int y, int w, int h, int palette);
void drawMenuWindowBack(int x, int y, int w, int h, int palette);
void drawMenuWindowBorder(int x, int y, int w, int h, int palette);
void drawMenuObjFrame(int x, int y, int w, int h, int xlu);
void drawMenuIcon(int x, int y, int w, int h, int type, int index);     // icon
void drawMenuSystemTiles(int x, int y, int w, int h, int palette, int flip, int bank, int chr);
int drawMenuText(int x, int y, int w, int h, int palette, int color, int align, int font, int value, int wrap,
                     int autoReturn);
int drawMenuNumber(int x, int y, int w, int h, int palette, int color, int align, int font, int value);
void drawMenuHpGauge(int x, int y, int percent);   // HP gauge
