#include <globaldefs.h>
#include "main/dss/RandomGenerator.hpp"

DssRand::RandomGenerator DssRand::s_random;


ARM void DssRand::initSeed()
{
    unsigned int buffer[8];
    unsigned int seed = 0;
    OS_GetLowEntropyData(buffer);
    for (int i = 0; i < 8; i++) {
        seed += buffer[i];
    }
    s_random.state = seed;
    s_random.multiplier = 0x5d588b65;
    s_random.increment = 0x269ec3;
}

ARM int DssRand::rand(int n) {
    unsigned int masked_n;
    
    DssRand::s_random.state = DssRand::s_random.multiplier * DssRand::s_random.state + DssRand::s_random.increment;

    masked_n = (unsigned int)n & 0xFFFF;

    if (masked_n != 0) {
        return ((((DssRand::s_random.state >> 16) * masked_n) >> 16) & 0xFFFF);
    }
    return ((DssRand::s_random.state >> 16) & 0xFFFF);
}