#pragma once
#include "Dual.h"
using Listener=Dual<sizeof(robot::aliases)/sizeof(robot::Alias)>;
union Workspace {
    Listener asr;
    KoyoriNano tts;
    Workspace(){}
    ~Workspace(){}
};
