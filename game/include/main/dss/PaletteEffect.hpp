#pragma once
#include <globaldefs.h>
#include "main/dss/DssUtils.hpp"
#include "main/dss/TextureObject.hpp"
#include "nnsys/g3d.hpp"

// palette color effects (rgb rate, blend toward a color, sepia)
extern NNSG3dResTex* g_paletteEffectTexture;             // last loaded model textures
extern int g_paletteRgbRateIndex;
extern dss::Fix32Vector3 g_paletteRgbRate;         // rgb rate
extern unsigned short g_paletteWork[0x800];     // palette work

void setPaletteEffectTexture(NNSG3dResTex* tex);
void setPaletteRgbRate(int index, dss::Fix32Vector3 rate);
void applyModelPaletteRgbRate(NNSG3dResTex* tex, dss::Fix32Vector3 rate);            // rgb rate on the palette of model textures
void applyPaletteRgbRate(unsigned short* palette, int size, dss::Fix32Vector3& rate);   // rgb rate
void blendPaletteToColor(unsigned short* palette, int size, dss::Fix32Vector3& color, dss::Fix32 rate);    // blend toward a color
void applyPaletteTone(unsigned short* palette, unsigned int size, int mode);  // tint, mode 1: sepia
float clampFloat(float value, float min, float max);
float maxFloat(float a, float b);                                    // max
float minFloat(float a, float b);                                    // min
void applyTexturePaletteRgbRate(TextureObject* texture, dss::Fix32Vector3& rgb);    // rgb rate on the palette of a texture
void blendModelPaletteToColor(NNSG3dResTex* tex, int r, int g, int b, dss::Fix32 rate);   // blend the palette of model textures
void applyModelPaletteSepia(NNSG3dResTex* tex);                                    // sepia on the palette of model textures
void applyPaletteSepia(NNSG3dResTex* tex);                                    // sepia
