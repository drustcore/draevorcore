#include "AiQuestAssistantRunnable.h"
#include "AiQuestAssistantMgr.h"
#include "AiQuestAssistantTypes.h"
#include "World.h"

void AiQuestAssistantRunnable::run()
{
    while (!World::IsStopped())
    {
        AiQaRequest* request = nullptr;
        if (sAiQuestAssistantMgr->TryPopRequest(request) && request)
            sAiQuestAssistantMgr->ProcessRequestOnWorkerThread(request);
        else
            ACE_Based::Thread::Sleep(200);
    }
}
