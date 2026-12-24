#include "main/dss/RegionInitializer.hpp"

static char s_noCode[] = "----";
const char* g_gameCode = s_noCode;
static RegionInitializer s_language;
static int s_region;
static int s_code;

ARM RegionInitializer::RegionInitializer()
{
    s_region = 3;
    setRegionGameCode();
}

ARM int getGameRegion()
{
    return s_region;
}

ARM void setRegionGameCode()
{
    switch (s_region) {
    case 1:
        g_gameCode = "yv5j";
        s_code = 0x998;
        break;
    case 2:
        g_gameCode = "yv5e";
        s_code = 0x400779;
        break;
    case 3:
        g_gameCode = "yv5p";
        s_code = 0x8002ac;
        break;
    default:
        g_gameCode = "----";
        s_code = 0;
        break;
    }
}

ARM int getGgid()
{
    return s_code;
}
