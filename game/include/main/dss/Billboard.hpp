#pragma once
#include <globaldefs.h>
#include "main/dss/RenderObject.hpp"

/* vtable 0x020c4404 */
struct Billboard : RenderObject3D {
    virtual void draw();                        // 0x020842c0

    BillboardVertex vertex_;                    // 0x48
    BillboardTexCoord texCoord_;                // 0x58
    BillboardVertex drawVertex_;                // 0x78
    BillboardTexCoord drawTexCoord_;            // 0x88
    dss::Vector2<dss::Fix32> texCoordOffset_;            // 0xA8 texture coordinate offset
    unsigned short color_;                      // 0xB0

    Billboard();                                // C2 0x02083da8
    void setVertex(const BillboardVertex* vertex);       // setVertex
    BillboardVertex* getVertex();                        // getVertex
    void setTexCoord(const BillboardTexCoord* texCoord);   // setTexCoord
    BillboardTexCoord* getTexCoord();                      // getTexCoord
    void setTexCoordOffset(const dss::Vector2<dss::Fix32>* offset);  // setTexCoordOffset
    void calcDrawVertex();                                    // calc the draw vertex/texcoord
    void setVertexColor(int color);                           // setColor
};


#ifndef BILLBOARD_CHARACTER_TU
#include "main/dss/TextureBillboard.hpp"
#endif
