#pragma once
#include <globaldefs.h>

// Menu system hooks called by the game part base (0x0203ed64...)

extern "C" {
    void loadMenuSystem(void);                   // load menu graphics
    void initMenuSystem(void);                   // init
    void setupMenuSystem(void);                   // start
    void terminateMenuSystem(void);                   // end
    void updateMenuSystem(void);
    void executeMenuSystem(void);                   // execute
    void drawMenuSystem(void);                   // draw
}

void setupMenuDisplays();                        // setup all menu displays
void disableMenuDisplays();                        // disable all menu displays
void updateMenuDisplays();
void executeMenuDisplays();
void drawMenuDisplays();
void moveMenuDisplays();                        // move all menu displays
void resetMenuDisplays();
void initMenuBg();
void updateMenuBg();
void executeMenuBg();
void transferMenuBg();
