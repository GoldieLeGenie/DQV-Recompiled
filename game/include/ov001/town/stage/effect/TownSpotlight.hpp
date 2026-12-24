#pragma once
#include <globaldefs.h>
#include "main/dss/DssUtils.hpp"
#include "main/dss/Sprite2D.hpp"
#include "main/window/MapPoint.hpp"

namespace twn {
    // one light circle drawn over a map point on both screens
    struct TownSpotlightLight {
        int size_;                                  // 0x00
        int index_;                                 // 0x04 map point
        int enable_;                                // 0x08
        dss::Fix32 unused_0c;                          // 0x0C
        int x_;                                     // 0x10
        int y_;                                     // 0x14
        dss::Fix32Vector3* pos_;                    // 0x18
        unsigned short color_;                      // 0x1C
        unsigned char alpha_;                       // 0x1E

        static MenuSprite sprite_[2];

        TownSpotlightLight();
        ~TownSpotlightLight();
        void activate(int index, dss::Fix32Vector3* pos);
        void deactivate();
        static void loadSprites();
        static void releaseSprites();
        void draw(int screen);
        void update();
    };

    // darkness over the screens with light circles around the map points
    struct TownSpotlight {
        static const int LIGHT_MAX = 8;

        int enable_;                                // 0x000
        int setup_;                                 // 0x004
        Sprite2D blind_;                         // 0x008
        TownSpotlightLight light_[LIGHT_MAX];    // 0x040
        dss::Fix32 unused_140;                         // 0x140

        TownSpotlight();
        ~TownSpotlight();
        void setup();
        void setLight(int index, dss::Fix32Vector3* pos);
        void clearLight(int index);
        void cleanup();
        void update();
        void draw();
        void setEnable(int enable);
        void setBlindAlpha(unsigned char alpha);
        void setBlindColor(int r, int g, int b);
    };
}
