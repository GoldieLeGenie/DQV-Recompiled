#include "main/global/DssApplication.hpp"
#include "main/global/GlobalSystem.hpp"
#include "main/dss/RandomGenerator.hpp"
#include "main/dss/SleepControl.hpp"

ARM void DssApplication::initialize(int arg)
{
    initSystem(arg);
    clearVram();
    resetBgObjVram();
    initDebugHook();
    initSleep();
    DssRand::initSeed();
    vf00();
}

ARM void DssApplication::run()
{
    gGlobalSystem.run(vf10());
}
