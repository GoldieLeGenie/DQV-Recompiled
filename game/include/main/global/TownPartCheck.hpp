#pragma once
#include <globaldefs.h>

// tells whether the town part is running (game part 4)
struct TownPartCheck {
    TownPartCheck();
    ~TownPartCheck();
    bool isTownPart();
};

extern TownPartCheck g_TownPartCheck;
