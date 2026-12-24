#pragma once
#include <globaldefs.h>
#include "main/dss/DssCore.hpp"


struct DssApplication {
    virtual void vf00();                        // called by initialize after the system init
    virtual void vf04();  
    virtual void vf08();  
    virtual void vf0c();  
    virtual int vf10();                          // first task given to GlobalSystem
    virtual void vf14();  

    void initialize(int arg);
    void run();
};

extern DssApplication g_DssApplication;

