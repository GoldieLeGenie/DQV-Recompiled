#include "ov005/fld/FieldSystem.hpp"
#include "main/window/NormalControl.hpp"
#include "ov005/fld/FieldPlayerManager.hpp"
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#endif

THUMB fld::FieldSystemPlayer::FieldSystemPlayer()
{
}

THUMB fld::FieldSystemPlayer::~FieldSystemPlayer()
{
}

THUMB void fld::FieldSystemPlayer::initialize()
{
    FieldPlayerManager::getSingleton().initialize();
    FieldPlayerManager::getSingleton().setup();
}

THUMB void fld::FieldSystemPlayer::terminate()
{
    FieldPlayerManager::getSingleton().cleanup();
    FieldPlayerManager::getSingleton().terminate();
}

THUMB void fld::FieldSystemPlayer::execute()
{
    window::gNormalControl.execute();
    FieldPlayerManager::getSingleton().execute();
}

THUMB void fld::FieldSystemPlayer::draw()
{
#ifdef DQV_NATIVE
    // Wide field: the party is drawn every frame.
    pc::setSpritesOnBothScreens(pc::wideFieldFrame());
#endif
    FieldPlayerManager::getSingleton().draw();
#ifdef DQV_NATIVE
    pc::setSpritesOnBothScreens(false);
#endif
}
