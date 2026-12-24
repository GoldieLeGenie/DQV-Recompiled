#include "main/dss/SystemText.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/BgBuffer.hpp"
#include "main/dss/VramRequest.hpp"

void* resources_[5];

THUMB void initSystemText(void* res0, void* res1, void* res2, void* res3, void* res4)
{
    for (int i = 0; i < 5; i++) {
        resources_[i] = NULL;
    }
    resources_[0] = res0;
    resources_[1] = res1;
    resources_[2] = res2;
    resources_[3] = res3;
    resources_[4] = res4;
    unsigned char* tile = (unsigned char*)getSystemTextData(1);
    for (int i = 0; i < 0xa0; i++) {
        flipTileHorizontal(tile, NULL);
        tile += 0x20;
    }
}

THUMB void* getSystemTextData(int index)
{
    return resources_[index];
}

THUMB void* getSystemTextPalette(int index)
{
    return resources_[index];
}

THUMB void loadSystemTextChars(int type, int screen1, int screen2)
{
    if (type == 0) {
        return;
    }
    int sub = 0;
    int second = 1;
    if (type == 3) {
        sub = 1;
        second = 0;
    }
    requestVramCopy(getBgCharVramType(screen1), 0, getSystemTextData(0), 0x1000);
    CharBuffer buffer;
    void* chr = getSystemTextData(3);
    initCharBuffer(&buffer, chr, 0x20, 8);
    requestVramCopy(0x13, 0x2000, chr, 0x2000);
    if (sub) {
        requestVramCopy(getBgCharVramType(screen1), 0x8000, getSystemTextData(0), 0x1000);
    }
    if (second) {
        requestVramCopy(getBgCharVramType(screen2), 0, getSystemTextData(0), 0x1000);
    }
}

THUMB void loadSystemTextPalettes(int type, int screen1, int screen2)
{
    if (type == 0) {
        return;
    }
    int second = 1;
    if (type == 3) {
        second = 0;
    }
    unsigned short* palette1 = (unsigned short*)getSystemTextPalette(2);
    unsigned short* palette2 = (unsigned short*)getSystemTextPalette(4);
    unsigned short defaultPalette[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x7fff};
    if (palette1 == NULL) {
        palette1 = defaultPalette;
    }
    if (palette2 == NULL) {
        palette2 = defaultPalette;
    }
    PaletteBuffer* bg = getBgPaletteBuffer(screen1);
    bg->loadColors(0xe, 0, palette1 + 0x10, 0x10);
    bg->loadColors(0xf, 0, palette1, 0x10);
    PaletteBuffer* obj = getObjPaletteBuffer(0);
    obj->loadColors(0xe, 0, palette2 + 0x10, 0x10);
    obj->loadColors(0xf, 0, palette2, 0x10);
    if (second == 0) {
        return;
    }
    bg = getBgPaletteBuffer(screen2);
    bg->loadColors(0xe, 0, palette1 + 0x10, 0x10);
    bg->loadColors(0xf, 0, palette1, 0x10);
    obj = getObjPaletteBuffer(1);
    obj->loadColors(0xe, 0, palette2 + 0x10, 0x10);
    obj->loadColors(0xf, 0, palette2, 0x10);
}
