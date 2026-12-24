#pragma once
#include <globaldefs.h>
#include "main/menu/MenuDisplay.hpp"
#include "main/dss/BgBuffer.hpp"

// One line of text drawn as sprites (gMenuDisplays.texts_: message window lines and name plate)
struct MenuTextDisplay : MenuDisplay {
    unsigned char charWidths_[0x100];           // 0x030
    unsigned short charCodes_[0x100];              // 0x130 char codes of the text
    char text_[0x62];                         // 0x330 copy of the text
    int noDelayCount_;                                // 0x394
    int centerOffset_;                                // 0x398
    int visibleWidth_;                          // 0x39C
    int visibleCount_;                          // 0x3A0
    int width_;                                 // 0x3A4
    int count_;                                 // 0x3A8
    int xlu_;                                   // 0x3AC
    CharBuffer char_;                        // 0x3B0
    char charData_[0x800];                      // 0x3C0
    int frame_;                                 // 0xBC0  draw the frame
    int frameWidth_;                            // 0xBC4
    int framePalette_;                                // 0xBC8
    int palette_;                               // 0xBCC
    int priority_;                              // 0xBD0
    int timer_;                                 // 0xBD4
#ifdef DQV_NATIVE
    int letterPalette_;                         // the letters' OBJ palette (-1: palette_)
#endif

    MenuTextDisplay();
    virtual void setup(int id);
    virtual void update(OamBuffer* main, OamBuffer* sub);
    virtual void execute(OamBuffer* main, OamBuffer* sub);
    virtual void draw(OamBuffer* main, OamBuffer* sub);
    void drawHiddenMask(OamBuffer* oam, int x, int y, int width, int height);
    void setText(int font, const char* text, int x, int y, int clear, int center);
    int setFramedText(int font, const char* text, int priority, int flag);
    void setVisibleCount(int count);
    void setVisibleWidth(int width);
    int getVisibleCount();
    int getCharCount();
    int getTextWidth();
    void clearScrolledLines(int scroll);
    void setTranslucent(int flag);
    void drawFrameSprite32(OamBuffer* oam, int x, int y, int chr);
    void drawFrameSprite16(OamBuffer* oam, int x, int y, int chr);
    void drawFrameSprite8(OamBuffer* oam, int x, int y, int chr);    // 8x16 sprite
    void storeText(const char* text);    // keep a copy of the text
};

