#include "ov005/fld/FieldSystem.hpp"
#include "main/cmn/ExtraMapLink.hpp"
#include "ov005/fld/FieldStage.hpp"
#include "ov005/fld/FieldSymbolManager.hpp"
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#endif

THUMB fld::FieldSystemStage::FieldSystemStage()
{
}

THUMB fld::FieldSystemStage::~FieldSystemStage()
{
}

THUMB void fld::FieldSystemStage::initialize()
{
    FieldStage::getSingleton()->initialize();
    cmn::g_extraMapLink.setup();
    FieldStage::getSingleton()->ChangeTime(1);
    FieldSymbolManager::getSingleton().initialize();
}

THUMB void fld::FieldSystemStage::terminate()
{
    FieldSymbolManager::getSingleton().terminate();
    FieldStage::getSingleton()->terminate();
}

THUMB void fld::FieldSystemStage::execute()
{
    FieldStage::getSingleton()->execute();
}

THUMB void fld::FieldSystemStage::draw()
{
#ifdef DQV_NATIVE
    // Wide field: its bottom-screen sprites (symbols, ships, carpet) are drawn
    // every frame.
    pc::setSpritesOnBothScreens(pc::wideFieldFrame());
#endif
    FieldStage::getSingleton()->draw();
    FieldStage::getSingleton()->drawPlayer();
#ifdef DQV_NATIVE
    pc::setSpritesOnBothScreens(false);
#endif
}
