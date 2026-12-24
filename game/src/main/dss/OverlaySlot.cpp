#include "main/dss/OverlaySlot.hpp"
#include "nitro/fs.hpp"

ARM OverlaySlot::OverlaySlot()
{
    loaded_ = 0;
    id_ = 0;
}

ARM OverlaySlot::~OverlaySlot()
{
}

ARM void OverlaySlot::load(int id)
{
    unload();
    FS_LoadOverlay(NULL, id);
    loaded_ = 1;
    id_ = id;
}

ARM void OverlaySlot::unload()
{
    if (loaded_ == 0) {
        return;
    }
    FS_UnloadOverlay(NULL, id_);
    loaded_ = 0;
}

ARM void loadOverlay(int id)
{
    FS_LoadOverlay(NULL, id);
}

ARM void unloadOverlay(int id)
{
    FS_UnloadOverlay(NULL, id);
}

unsigned int g_padLockKey = 0x120071fe;

ARM void setPadLock(int flag)
{
    if (flag != 0) {
        g_padLockKey |= 0x8000;
    }
}

ARM int isPadInputBlocked()
{
    return g_padLockKey == 0x1200f1fe;
}
