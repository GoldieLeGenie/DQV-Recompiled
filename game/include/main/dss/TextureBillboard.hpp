#pragma once
#include "main/dss/Billboard.hpp"
/* vtable 0x020c1c44 */
struct TextureBillboard : Billboard {
#ifndef BILLBOARD_CHARACTER_TU
    virtual void draw();                        // never defined: key function so the vtable is only emitted by BillboardCharacter.cpp
#endif

    void* texture_;                             // 0xB4

    void setupBillboard(const BillboardVertex* vertex, const BillboardTexCoord* texCoord, void* texture);
    void releaseTexture();
    void changeTexture(int a);
};
