#include "main/task/ExecTask.hpp"
#include "main/btl/BattleAutoFeed.hpp"
#include "main/menu/MenuAPI.hpp"
#include "main/global/Global.hpp"
#include "main/global/GlobalSystem.hpp"

THUMB ExecTask::ExecTask()
{
    flag_.clear();
}

THUMB ExecTask::~ExecTask()
{
    flag_.clear();
}

THUMB bool ExecTask::execute()
{
    if (!flag_.check(1)) {
        flag_.flag_ |= 1;
        setup();
    } else {
        exec();
        if (flag_.check(2)) {
            cleanup();
            flag_.clear();
            return false;
        }
    }
    return true;
}

THUMB void ExecTask::setup()
{
    MenuAPI::openBattleMessage();
    MenuAPI::addMessage(0);
}

THUMB void ExecTask::exec()
{
    if (isEnd()) {
        flag_.flag_ |= 2;
    }
}

THUMB void ExecTask::terminate()
{
    flag_.flag_ |= 2;
}

THUMB void ExecTask::cleanup()
{
    flag_.clear();
}

THUMB bool ExecTask::isEnd()
{
    if (gGlobalSystem.getCurrentPart() == 5) {
        if (BattleAutoFeed::isEndMessageSend()) {
            return true;
        }
    } else if (MenuAPI::isFinishMessageWindow()) {
        return true;
    }
    return false;
}

THUMB void ExecTaskManager::initialize()
{
    clear();
}

THUMB void ExecTaskManager::terminate()
{
    flag_.clear();
}

THUMB bool ExecTaskManager::execute()
{
    if (!flag_.check(1)) {
        flag_.flag_ |= 1;
        initialize();
    } else if (!flag_.check(2)) {
        if (pExecTask_[currentId_] != 0) {
            if (!pExecTask_[currentId_]->execute()) {
                currentId_++;
                if (pExecTask_[currentId_] == 0) {
                    flag_.flag_ |= 2;
                }
            }
        } else {
            flag_.flag_ |= 2;
        }
    } else {
        terminate();
    }
    if (flag_.check(2)) {
        return false;
    }
    return true;
}

THUMB void ExecTaskManager::clear()
{
    currentId_ = 0;
    for (int i = 0; i < 16; i++) {
        pExecTask_[i] = 0;
    }
}

THUMB void ExecTaskManager::resister(int index, ExecTask* execTask)
{
    pExecTask_[index] = execTask;
}

THUMB ExecTask2::ExecTask2()
{
    flag_.clear();
    autoMessage_ = 0;
}

THUMB ExecTask2::~ExecTask2()
{
    flag_.clear();
}

THUMB bool ExecTask2::execute()
{
    if (!flag_.check(1)) {
        flag_.clear();
        flag_.flag_ |= 1;
        setup();
    }
    exec();
    if (flag_.check(2)) {
        cleanup();
        flag_.clear();
        return false;
    }
    return true;
}

THUMB void ExecTask2::exec()
{
    if (isEnd()) {
        flag_.flag_ |= 2;
    }
}

THUMB bool ExecTask2::isEnd()
{
    if (gGlobalSystem.getCurrentPart() == 5) {
        if (autoMessage_) {
            if (BattleAutoFeed::isEndMessage()) {
                return true;
            }
        } else if (BattleAutoFeed::isEndMessageSend()) {
            return true;
        }
    } else if (MenuAPI::isFinishMessageWindow()) {
        return true;
    }
    return false;
}

THUMB void ExecTaskManager2::initialize()
{
    clear();
    initialize_user();
}

THUMB void ExecTaskManager2::terminate()
{
    terminate_user();
    flag_.clear();
}

THUMB bool ExecTaskManager2::execute()
{
    if (!flag_.check(1)) {
        flag_.flag_ |= 1;
        initialize();
    }
    if (!flag_.check(2)) {
        if (pExecTask_[currentId_] != 0) {
            if (!pExecTask_[currentId_]->execute()) {
                currentId_++;
                if (pExecTask_[currentId_] == 0) {
                    flag_.flag_ |= 2;
                }
            }
        } else {
            flag_.flag_ |= 2;
        }
    }
    if (flag_.check(2)) {
        terminate();
        return false;
    }
    return true;
}

THUMB void ExecTaskManager2::clear()
{
    currentId_ = 0;
    for (int i = 0; i < 16; i++) {
        pExecTask_[i] = 0;
    }
}

THUMB void ExecTaskManager2::resister(int index, ExecTask2* execTask)
{
    pExecTask_[index] = execTask;
}
