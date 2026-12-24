#pragma once
#include <globaldefs.h>

namespace btl
{
    struct BattleSystemStub {
        int unused_00;                             // 0x00

        BattleSystemStub();
        static BattleSystemStub* getSingleton();
        void initialize();
        void terminate();
        void execute();
        void draw();
    };
} // namespace btl
