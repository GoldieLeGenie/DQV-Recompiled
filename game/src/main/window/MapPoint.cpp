#pragma thumb on
#include "main/window/MapPoint.hpp"
#include "main/dss/DisplayManager.hpp"
#include "nnsys/g3d.hpp"
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#endif

int gMapPointsShown;
static dss::Fix32Vector3 s_pointPos[64];
static dss::Vector2<int> s_pointScreenPos[64][2];
#ifdef DQV_NATIVE
static dss::Vector2<int> s_pointPlace[64][2];

dss::Vector2<int>* getProjectedPointPlace(int index)
{
    return &s_pointPlace[index][getDisplayFrame() & 1];
}
#endif

void setProjectedPointPos(int index, dss::Fix32Vector3& pos)
{
    s_pointPos[index] = pos;
}

dss::Vector2<int>* getProjectedPointScreenPos(int index)
{
    return &s_pointScreenPos[index][getDisplayFrame() & 1];
}

extern "C" void projectMapPoints(void)
{
    if (gMapPointsShown) {
        int screen = (getDisplayFrame() & 1) ? 1 : 0;
        for (int i = 0; i < 64; i++) {
            const bool outside =
                func_02082a0c((VecFx32*)&s_pointPos[i], &s_pointScreenPos[i][screen].vx, &s_pointScreenPos[i][screen].vy) == -1;
#ifdef DQV_NATIVE
            s_pointPlace[i][screen] = s_pointScreenPos[i][screen];
#endif
            if (outside) {
#ifdef DQV_NATIVE
                // 16:9 battles: places in the band around the screen stay (the
                // monsters show there, and their name plates); those beyond
                // its sides, seen closer, keep their plate at its edge.
                dss::Vector2<int>& at = s_pointScreenPos[i][screen];
                if (pc::battlePlateSide() > 0 && at.vy >= -pc::battleBandRows && at.vy < 192) {
                    constexpr int left = -pc::battleBandSide, right = 255 + pc::battleBandSide;
                    at.vx = at.vx < left ? left : at.vx > right ? right : at.vx;
                    continue;
                }
#endif
                s_pointScreenPos[i][screen].vx = -1;
                s_pointScreenPos[i][screen].vy = -1;
            }
        }
    }
}
