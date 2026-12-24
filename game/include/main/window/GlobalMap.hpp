#pragma once
#include <globaldefs.h>
#include "main/window/WorldMap.hpp"

namespace window {
    /* vtable 0x020942c4 */
    class GlobalMap : public WorldMap {
    public:
        MenuSprite veilSprite_;                       // 0xA8 veil sprite

        GlobalMap();
        ~GlobalMap();
        virtual void setup();
        virtual void cleanup();
        virtual void draw();
        virtual void load();
        virtual void clear();
        virtual void playerMapPosition();
        virtual void setAlpha(unsigned char alpha);
        void drawVeilMap();
        void veilDraw(int x, int y, bool veil);
        static dss::Vector2<int> convertMapPos(int x, int y);
    };
}
