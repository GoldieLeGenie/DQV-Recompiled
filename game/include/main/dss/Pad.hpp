#pragma once
#include <globaldefs.h>
#include "main/dss/OverlaySlot.hpp"

namespace dss {
    struct Pad {
        unsigned short playMask_;               // 0x00 keys still read from the pad while playing
        unsigned short wait_;                   // 0x02 frames before the record/play starts
        unsigned short playCount_;              // 0x04
        unsigned short mode_;                   // 0x06 0: none, 1: record, 2: play
        unsigned short recordCount_;            // 0x08
        unsigned short playIndex_;              // 0x0A
        int keepRecording_;                             // 0x0C record buffer full: onRecordFull instead of stopping
        int playFromFile_;                             // 0x10 play the record file block by block
        int recordBlock_;                             // 0x14 next block of the record file
        char fileName_[0x80];                   // 0x18 record file
        int noFileLoad_;                             // 0x98 nonzero: do not read the record file
        unsigned short trig_;                   // 0x9C
        unsigned short cont_;                   // 0x9E
        unsigned short repeat_;                 // 0xA0
        unsigned short release_;                // 0xA2
        unsigned short unused_a4;                  // 0xA4
        unsigned short dir_;                    // 0xA6
        int unused_a8;                             // 0xA8
        unsigned int repeatTimer_[12];          // 0xAC
        unsigned short mask_;                   // 0xDC
        int maskL_;                             // 0xE0

        Pad();
        void init();                // init
        void readKeys();                // read the keys
        void update();                // update
        int pad();                              // held keys & enable mask
        int padDir();                           // direction
        int edge();                             // triggered keys & enable mask
        int repeat();                 // repeat keys & enable mask
        int isResetComboHeld();                 // L+R+SELECT+START held
        void setMaskL(int flag);        // flag != 0: mask out the L button
        void onRecordFull();                // record buffer full
        void stopRecord();                // stop recording
        int loadRecordBlock();                 // load the next block of the record file
        void startPlayWithMask(unsigned short playMask);    // start playing, keeping playMask keys
        void startPlay();                // start playing
        void restartPlay();                // play again
        unsigned short getPlayKeys();      // next played keys
        void recordKeys(unsigned short keys);     // record keys
        void stopPlay();                // stop playing
        void clearRecord();                // clear the record
        void addRecordKeys(unsigned short keys, int count);  // record keys count times
        void addRecordPresses(unsigned short keys, int count);  // record count presses of keys
    };

    extern Pad g_Pad;
}

extern unsigned short g_padRecordBuffer[7201];      // recorded keys (0xFFFF: end)

