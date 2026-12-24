#pragma once
#include <globaldefs.h>
#include "main/dss/BgBuffer.hpp"
#include "main/dss/Font.hpp"

// text drawing state of the BG text engine
struct BgText {
    int size_;                                  // 0x00 font size (12 or 10)
    Font font12_;                            // 0x04
    Font font10_;                            // 0x14
    Font subFont12_;                         // 0x24 latin chars
    Font subFont10_;                         // 0x34 latin chars
    unsigned char charWidths_[0x100];           // 0x044 widths of the last text
    unsigned short charCodes_[0x100];           // 0x144 chars of the last text
    int count_;                                 // 0x344 char count of the last text
    int width_;                                 // 0x348 width of the last text
    int height_;                                // 0x34C height of the last text
    Font* font_;                             // 0x350
    Font* subFont_;                          // 0x354
    int lineHeight_;                            // 0x358
    int mode_;                                  // 0x35C full-width digits glyphs (1 or 2)
};

extern BgText g_BgText;

void initBgText();                        // init
void loadBgFont12(void* data, void* subData);   // load the 12 dots fonts
void loadBgFont10(void* data, void* subData);   // load the 10 dots fonts
int drawBgText(CharBuffer* buffer, int x, int y, int color, const char* text);   // draw a text (NULL: measure)
int drawBgTextWrapped(CharBuffer* buffer, int x, int y, int color, const char* text, int wrap);
int drawBgChar(G2dCharCanvas* canvas, int x, int y, int color, unsigned short c);    // draw a char (NULL: width)
void setBgTextFontSize(int size);                // set the font size
int getBgTextLineHeight(int size);                 // line height
int getBgTextCharWidths(unsigned char* widths, int max);   // char widths of the last text
int getBgTextWidth();                         // width of the last text
int getBgTextCharCodes(unsigned short* codes, int size);  // char codes of the last text

extern "C" void setBgTextDigitMode(int mode);           // set the full-width digits glyphs mode
