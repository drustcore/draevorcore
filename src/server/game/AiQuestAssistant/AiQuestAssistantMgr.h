////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - central orchestrator
//
// Singleton, following this codebase's own convention (see
// InstanceSaveMgr.h: `ACE_Singleton<InstanceSaveManager, ACE_Thread_Mutex>`).
//
// Threading contract (see docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md):
//   - HandleRequest()             : MAIN thread only (called from the gossip CreatureScript)
//   - ProcessResults()            : MAIN thread only (called once per tick from World::Update())
//   - ProcessRequestOnWorkerThread(): WORKER thread only (called from AiQuestAssistantRunnable::run())
// A Player* is never touched from the worker thread. Never call
// ProcessRequestOnWorkerThread from the main thread or vice versa.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_MGR_H
#define AI_QUEST_ASSISTANT_MGR_H

#include "Common.h"
#include "AiQuestAssistantTypes.h"
#include "LockedQueue.h"
#include <ace/Thread_Mutex.h>
#include <memory>
#include <unordered_map>
#include <atomic>

class IAiProvider;
class Player;

class AiQuestAssistantMgr
{
    public:
        static AiQuestAssistantMgr* instance();

        void LoadConfig();
        bool IsEnabled() const { return m_enabled; }
        uint32 GetMinSecurityLevelUse() const { return m_minSecurityLevelUse; }
        uint32 GetMinSecurityLevelApply() const { return m_minSecurityLevelApply; }

        // Main-thread entry point from the gossip NPC. Returns text to show
        // the player immediately (deterministic categories finish inline;
        // AI categories return an "analysis started" acknowledgement and
        // deliver the real result later via ProcessResults()).
        std::string HandleRequest(AiQaRequestType type, Player* player, uint32 numericParam);

        // Call once per tick from World::Update(), main thread only.
        void ProcessResults();

        // Called only from AiQuestAssistantRunnable::run() on the worker thread.
        bool TryPopRequest(AiQaRequest*& outRequest) { return m_requestQueue.next(outRequest); }
        void ProcessRequestOnWorkerThread(AiQaRequest* request);

    private:
        AiQuestAssistantMgr();
        ~AiQuestAssistantMgr();
        AiQuestAssistantMgr(AiQuestAssistantMgr const&) = delete;
        AiQuestAssistantMgr& operator=(AiQuestAssistantMgr const&) = delete;

        bool CheckAndUpdateRateLimit(uint32 accountId);
        std::string RunAiTurnLoop(uint32 questId, bool wantsProposal, uint32 accountId, std::string& outError);

        bool m_enabled;
        std::string m_apiKey;
        std::string m_workspaceId;
        std::string m_model;
        uint32 m_maxTokens;
        uint32 m_timeoutMs;
        uint32 m_maxRetries;
        uint32 m_maxToolIterations;
        uint32 m_minSecurityLevelUse;
        uint32 m_minSecurityLevelApply;
        uint32 m_rateLimitSeconds;
        uint32 m_maxQueueDepth;

        std::unique_ptr<IAiProvider> m_provider;

        ACE_Based::LockedQueue<AiQaRequest*, ACE_Thread_Mutex> m_requestQueue;
        ACE_Based::LockedQueue<AiQaResult*, ACE_Thread_Mutex> m_resultQueue;

        // Only ever read/written from the main thread (HandleRequest runs on
        // the main thread), so no additional lock is needed here.
        std::unordered_map<uint32, time_t> m_lastRequestTime;

        uint64 m_nextRequestId;
        std::atomic<uint32> m_pendingCount;
};

#define sAiQuestAssistantMgr AiQuestAssistantMgr::instance()

#endif
