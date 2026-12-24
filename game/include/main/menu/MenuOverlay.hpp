#pragma once
#include <globaldefs.h>
#include "main/dss/OverlaySlot.hpp"

extern OverlaySlot gMenuOverlaySlot;            // materiel menu overlay
extern OverlaySlot gPartOverlaySlot;            // town/battle menu overlay

void loadMaterielMenuOverlay(int menu);                // load the overlay of a materiel menu
void loadWindowOverlay(int menu);                // load the overlay of the town (1), battle (2) or ov020 (3) menus
void unloadWindowOverlay();                        // unload the menu overlay
