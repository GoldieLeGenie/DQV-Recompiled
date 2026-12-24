#ifndef GX_GEOMETRY_H
#define GX_GEOMETRY_H
#include <nitro/native_g3.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <nitro/card.h>
#include <nitro/reg.h>

static inline void GX_Vtx16(u16 x, u16 y, u16 z) {
    G3_WRITE(0x23, x | (y << 16));
    G3_WRITE(0x23, z);
}

static inline void GX_TexCoord(u32 s, u32 t) {
    G3_WRITE(0x22, ((u16)(s16)(s >> 8)) | (((u16)(s16)(t >> 8)) << 16));
}

#ifdef __cplusplus
}
#endif

#endif // GX_GEOMETRY_H