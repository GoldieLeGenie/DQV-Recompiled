#pragma once
#include <globaldefs.h>

// Overlay loaded on demand (one at a time)
struct OverlaySlot {
    int loaded_;                                // 0x00
    int id_;                                    // 0x04

    OverlaySlot();
    ~OverlaySlot();
    void load(int id);              // load (unloads the previous one)
    void unload();                    // unload
};

extern OverlaySlot gPartOverlaySlot;            // window overlay of the game parts (18-20)
extern OverlaySlot gMenuOverlaySlot;

void loadWindowOverlay(int type);                // load the window overlay: 1 = 19, 2 = 18, 3 = 20
void unloadWindowOverlay();                        // unload the window overlay
void loadOverlay(int id);                  // FS_LoadOverlay
void unloadOverlay(int id);                  // FS_UnloadOverlay
void setPadLock(int flag);                // flag != 0: set bit 15 of g_padLockKey
int isPadInputBlocked();                         // g_padLockKey has bit 15 set

extern unsigned int g_padLockKey;
