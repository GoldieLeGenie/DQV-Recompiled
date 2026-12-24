#pragma once
#include <globaldefs.h>


struct GameTask {
#ifdef DQV_NATIVE
    virtual void vf00() = 0;
    virtual void vf04() = 0;
    virtual void vf08() = 0;
    virtual void vf0c() = 0;
    virtual void vf10() = 0;
#else
    virtual void vf00();                        // called when the task starts
    virtual void vf04();                        // called when the task ends
    virtual void vf08();                        // called every frame
    virtual void vf0c();                        // called every frame
    virtual void vf10();                        // called every frame
#endif
};


struct GameTaskHook {
    // vtable                                   // 0x00
    void (*changeHook_)();                           // 0x04  called once after a task change
    void (*frameHook_)();                           // 0x08  called every frame

    virtual void vf00();
    virtual void vf04();
    virtual void vf08();
    virtual void vf0c();
    virtual void vf10();
};


struct GlobalSystem {
    GameTask* task_[24];                     // 0x00
    GameTask* currentTask_;                  // 0x60
    int part_id_;                               // 0x64  current task
    int prevPartId_;                            // 0x68
    int nextPartId_;                            // 0x6C
    int unused_70;                                 // 0x70
    int callChangeHook_;                                 // 0x74  call the task change hook once
    int taskSetupPending_;                                 // 0x78
    int frameCount_;                            // 0x7C  frames of the current task

    GlobalSystem();
    ~GlobalSystem();
    void run(int partId);                      // run (never returns)
    void registerTask(int partId, GameTask* task);   // register task
    void setNextPart(int partId);                      // set next task
    int getNextPart();                                 // next task
    int getCurrentPart();                                 // current task (13 = battle auto feed)
    int isCurrentPart(int partId);                       // part_id_ == partId
    static void setFrameHook(void (*func)());
    static void setTaskChangeHook(void (*func)());
    static void setTaskEndHook(void (*func)());
    static void startTask(GameTask* task);
    static void endTask(GameTask* task);
    static void executeTask(GameTask* task);
#ifdef DQV_NATIVE
    void nativeStart(int partId);
    bool nativeStep();
    void nativeStop();
#endif
};

extern GlobalSystem gGlobalSystem;
