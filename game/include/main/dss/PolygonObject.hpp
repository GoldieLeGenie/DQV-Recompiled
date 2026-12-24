#pragma once
#include <globaldefs.h>
#include "main/dss/RenderObject.hpp"

struct PolygonVertex {
    dss::Vector3<dss::Fix16> v[4];
};

/* vtable 0x020c4440 */
struct PolygonObject : RenderObject3D {
    virtual void draw();                        // 0x0208383c

    PolygonVertex vertex_;                      // 0x48
    BillboardTexCoord texCoord_;                // 0x60
    dss::Vector3<char> color_;                  // 0x80 color (r, g, b)

    void setVertex(const PolygonVertex* vertex);         // setVertex
    void setTexCoord(const BillboardTexCoord* texCoord);   // setTexCoord
    void drawQuad();                                    // draw the textured quad
};
