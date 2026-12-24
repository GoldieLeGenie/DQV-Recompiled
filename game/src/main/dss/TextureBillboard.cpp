#include "main/dss/Billboard.hpp"

ARM void TextureBillboard::setupBillboard(const BillboardVertex* vertex, const BillboardTexCoord* texCoord, void* texture)
{
    texture_ = texture;
    ((TextureObject*)texture)->loadToVram(1);
    setVertex(vertex);
    setTexCoord(texCoord);
    RenderObject::texture_ = texture_;
}

ARM void TextureBillboard::releaseTexture()
{
    ((TextureObject*)texture_)->freeVram();
}

ARM void TextureBillboard::changeTexture(int a)
{
    ((TextureObject*)texture_)->transferFrom((TextureObject*)(void*)a, 0);
}

#ifdef DQV_NATIVE
// The ROM's vtables use Billboard::draw and RenderObject::draw for these slots.
void TextureBillboard::draw() { Billboard::draw(); }
void RenderObject3D::draw() { RenderObject::draw(); }
#endif
