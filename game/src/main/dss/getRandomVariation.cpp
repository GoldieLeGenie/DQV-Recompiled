#include "main/dss/DssUtils.hpp"
#include "main/dss/RandomGenerator.hpp"

THUMB int dss::getRandomVariation(int value, int under, int over)
{
    return value * (100 - under + DssRand::rand(under + over + 1)) / 100;
}
