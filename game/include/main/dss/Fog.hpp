#pragma once
#include <globaldefs.h>
#include "main/dss/DssUtils.hpp"

extern int g_fogEnable;                       // fog enabled
extern dss::Fix32 g_fogRate[2];
extern int g_fogOffset[2];                    // fog offset of each screen
extern unsigned int g_fogTable[2][8];        // fog table of each screen

void initFog();                        // init
void setFogOffset(int side, int offset);    // fog offset
void setFogRate(int side, dss::Fix32 rate);   // fog rate
void setFogColor(int r, int g, int b);     // fog color
void setFogEnable(int enable);              // fog enable
void updateFog();                        // update
