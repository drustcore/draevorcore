////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - dedicated worker thread
//
// Mirrors TCSoapRunnable (src/server/worldserver/TCSoap/TCSoap.h,
// started the same way from Master.cpp) - this is the project's own
// established pattern for "a thread that talks to the outside world without
// blocking the main simulation thread". See
// docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_RUNNABLE_H
#define AI_QUEST_ASSISTANT_RUNNABLE_H

#include "Threading.h"

class AiQuestAssistantRunnable : public ACE_Based::Runnable
{
    public:
        void run() override;
};

#endif
