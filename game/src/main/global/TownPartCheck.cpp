#pragma ipa file
#include "main/global/TownPartCheck.hpp"
#include "main/global/GlobalSystem.hpp"

THUMB TownPartCheck::TownPartCheck()
{
}

THUMB TownPartCheck::~TownPartCheck()
{
}

THUMB bool TownPartCheck::isTownPart()
{
    if (gGlobalSystem.isCurrentPart(4)) {
        return true;
    }
    return false;
}

TownPartCheck g_TownPartCheck;
