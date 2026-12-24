#include "main/menu/MenuOverlay.hpp"
#include "main/dss/DssUtils.hpp"

OverlaySlot gMenuOverlaySlot;
OverlaySlot gPartOverlaySlot;

THUMB void loadMaterielMenuOverlay(int menu)
{
    switch (menu) {
        case 0:
            break;
        case 1:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(23));
            break;
        case 2:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(26));
            break;
        case 3:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(27));
            break;
        case 4:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(29));
            break;
        case 5:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(30));
            break;
        case 6:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(25));
            break;
        case 7:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(31));
            break;
        case 8:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(32));
            break;
        case 9:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(33));
            break;
        case 10:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(28));
            break;
        case 13:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(24));
            break;
        case 11:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(34));
            break;
        case 12:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(35));
            break;
        case 14:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(36));
            break;
        case 15:
            gMenuOverlaySlot.load(DQV_OVERLAY_ID(37));
            break;
    }
}

THUMB void loadWindowOverlay(int menu)
{
    switch (menu) {
        case 1:
            gPartOverlaySlot.load(DQV_OVERLAY_ID(19));
            break;
        case 2:
            gPartOverlaySlot.load(DQV_OVERLAY_ID(18));
            break;
        case 3:
            gPartOverlaySlot.load(DQV_OVERLAY_ID(20));
            break;
    }
}

THUMB void unloadWindowOverlay()
{
    gPartOverlaySlot.unload();
}
