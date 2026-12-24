#include "ov005/fld/FieldSystem.hpp"
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#endif

THUMB fld::FieldSystemWorldMap::FieldSystemWorldMap()
{
}

THUMB fld::FieldSystemWorldMap::~FieldSystemWorldMap()
{
}

THUMB void fld::FieldSystemWorldMap::initialize()
{
    imageMap.setup(&FieldSystem::getSingleton()->render_);
}

THUMB void fld::FieldSystemWorldMap::terminate()
{
    imageMap.cleanup();
}

THUMB void fld::FieldSystemWorldMap::execute()
{
    imageMap.execute();
}

THUMB void fld::FieldSystemWorldMap::draw()
{
#ifdef DQV_NATIVE
    pc::setDrawLayer(1); // the top screen's map: an inset in the wide field
#endif
    imageMap.draw();
#ifdef DQV_NATIVE
    pc::setDrawLayer(0);
#endif
}

THUMB void fld::FieldSystemWorldMap::openAreaMap()
{
    imageMap.open();
}

THUMB void fld::FieldSystemWorldMap::closeAreaMap()
{
    imageMap.close();
}

THUMB bool fld::FieldSystemWorldMap::isAreaMapOpen()
{
    return imageMap.isOpen();
}

THUMB bool fld::FieldSystemWorldMap::isAreaMapClose()
{
    return imageMap.isClose();
}
