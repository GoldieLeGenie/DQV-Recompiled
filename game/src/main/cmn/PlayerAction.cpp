#include "main/cmn/PlayerAction.hpp"

THUMB cmn::PlayerAction::PlayerAction()
{
}

THUMB cmn::PlayerAction::~PlayerAction()
{
}

THUMB void cmn::PlayerAction::initialize()
{
}

THUMB void cmn::PlayerAction::terminate()
{
}

THUMB void cmn::PlayerAction::inputPad(int dir)
{
    padInput_ = 1;
    dirInput_ = dir << 13;
}

THUMB void cmn::PlayerAction::inputClear()
{
    padInput_ = 0;
}
