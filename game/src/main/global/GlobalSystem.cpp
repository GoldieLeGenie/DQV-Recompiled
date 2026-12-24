#include "main/global/GlobalSystem.hpp"
#include "main/dss/MainHeap.hpp"
#include "main/dss/ArrayWarning.hpp"
#ifdef DQV_NATIVE
#include <stdexcept>
#include "nitro/os.hpp"
#include "Input.hpp"
#endif

GlobalSystem gGlobalSystem;
static void (*s_endHook)();
static GameTaskHook s_hook;

ARM GlobalSystem::GlobalSystem()
{
#ifdef DQV_NATIVE
    for (auto& task : task_) task = nullptr;
#endif
    currentTask_ = 0;
    part_id_ = 0;
    prevPartId_ = -1;
    nextPartId_ = -1;
    unused_70 = 1;
    taskSetupPending_ = 1;
    frameCount_ = 0;
}

ARM GlobalSystem::~GlobalSystem()
{
}

ARM void GlobalSystem::run(int partId)
{
#ifdef DQV_NATIVE
    nativeStart(partId);
    while (nativeStep()) OS_Wait();
#else
    part_id_ = partId;
    markHeapBlocks(&g_MainHeap);
    while (1) {
        int id = part_id_;
        if (id >= 24) {
            reportArrayError(id, 24);
        }
        if (id < 0) {
            reportArrayError(id, 24);
        }
        currentTask_ = task_[id];
        startTask(currentTask_);
        while (true) {
            executeTask(currentTask_);
            if (s_hook.frameHook_ != 0) {
                s_hook.frameHook_();
            }
            if (nextPartId_ != -1) {
                break;
            }
            frameCount_++;
        }
        endTask(currentTask_);
        prevPartId_ = part_id_;
        part_id_ = nextPartId_;
        nextPartId_ = -1;
        if (callChangeHook_ != 0) {
            callChangeHook_ = 0;
            if (s_hook.changeHook_ != 0) {
                s_hook.changeHook_();
            }
        }
    }
#endif
}

ARM void GlobalSystem::registerTask(int partId, GameTask* task)
{
#ifdef DQV_NATIVE
    if (partId < 0 || partId >= 24 || !task) throw std::runtime_error("Invalid native game task registration");
#endif
    if (partId >= 24) {
        reportArrayError(partId, 24);
    }
    if (partId < 0) {
        reportArrayError(partId, 24);
    }
    task_[partId] = task;
}

ARM void GlobalSystem::setNextPart(int partId)
{
    nextPartId_ = partId;
}

ARM int GlobalSystem::getNextPart()
{
    return nextPartId_;
}

ARM int GlobalSystem::getCurrentPart()
{
    return part_id_;
}

ARM int GlobalSystem::isCurrentPart(int partId)
{
    return part_id_ == partId;
}

ARM void GlobalSystem::setFrameHook(void (*func)())
{
    s_hook.frameHook_ = func;
}

ARM void GlobalSystem::setTaskChangeHook(void (*func)())
{
    s_hook.changeHook_ = func;
}

ARM void GlobalSystem::setTaskEndHook(void (*func)())
{
    s_endHook = func;
}

ARM void GlobalSystem::startTask(GameTask* task)
{
    task->vf00();
}

ARM void GlobalSystem::endTask(GameTask* task)
{
    task->vf04();
    if (s_endHook != 0) {
        s_endHook();
    }
}

ARM void GlobalSystem::executeTask(GameTask* task)
{
    task->vf08();
    task->vf0c();
    task->vf10();
}

ARM void GameTaskHook::vf00()
{
}

ARM void GameTaskHook::vf04()
{
}

ARM void GameTaskHook::vf08()
{
}

ARM void GameTaskHook::vf10()
{
}

ARM void GameTaskHook::vf0c()
{
}

#ifdef DQV_NATIVE
// Diagnostics: counts the game parts started (a town reloaded keeps its id).
int g_nativePartStarts;
// Same task lifecycle as the original loop, exposed one frame at a time so
// the host can process window events and stop without a forced termination.
void GlobalSystem::nativeStart(int partId) {
    if (partId < 0 || partId >= 24 || !task_[partId]) throw std::runtime_error("Game scene not ported or registered");
    if (currentTask_) nativeStop();
    part_id_ = partId; prevPartId_ = -1; nextPartId_ = -1;
    markHeapBlocks(&g_MainHeap);
    currentTask_ = task_[partId];
    startTask(currentTask_);
}
bool GlobalSystem::nativeStep() {
    if (!currentTask_) return false;
    executeTask(currentTask_);
    // Display registers, OAM and VRAM uploads are finalized by vf10 after its
    // VBlank wait. Present here, before a scene transition frees its resources.
    pc::completeNativeFrame();
    if (s_hook.frameHook_) s_hook.frameHook_();
    if (nextPartId_ == -1) {
        frameCount_++;
        return true;
    }
    const auto next = nextPartId_;
    if (next < 0 || next >= 24 || !task_[next]) throw std::runtime_error("Game scene not ported or registered");
    endTask(currentTask_);
    prevPartId_ = part_id_; part_id_ = next; nextPartId_ = -1;
    if (callChangeHook_ != 0) {
        callChangeHook_ = 0;
        if (s_hook.changeHook_ != 0) s_hook.changeHook_();
    }
    currentTask_ = task_[part_id_];
    g_nativePartStarts++;
    startTask(currentTask_);
    return true;
}
void GlobalSystem::nativeStop() {
    if (currentTask_) endTask(currentTask_);
    currentTask_ = nullptr; nextPartId_ = -1;
}
#endif
