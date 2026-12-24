#pragma ipa file
#include "main/btl/BattleSystemStub.hpp"

THUMB btl::BattleSystemStub::BattleSystemStub()
{
    static int unk;
}

THUMB btl::BattleSystemStub* btl::BattleSystemStub::getSingleton()
{
    static BattleSystemStub m_singleton;
    return &m_singleton;
}

THUMB void btl::BattleSystemStub::initialize()
{
}

THUMB void btl::BattleSystemStub::terminate()
{
}

THUMB void btl::BattleSystemStub::execute()
{
}

THUMB void btl::BattleSystemStub::draw()
{
}
