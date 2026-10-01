////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant
// See docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md for the full design and
// docs/AI_QUEST_ASSISTANT_RESEARCH.md for the verified APIs this module
// is built on.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_TYPES_H
#define AI_QUEST_ASSISTANT_TYPES_H

#include "Define.h"
#include <string>
#include <vector>

// One menu action = one request type. Kept 1:1 with the gossip menu options
// in npc_ai_quest_assistant.cpp so the mapping is easy to audit.
enum class AiQaRequestType : uint8
{
    ANALYZE_QUEST           = 1, // uses AI
    TEST_QUEST              = 2, // deterministic only, no AI call
    FIND_QUEST_PROBLEMS     = 3, // deterministic only, no AI call
    ANALYZE_NPC             = 4, // deterministic only, no AI call
    ANALYZE_GAMEOBJECT      = 5, // deterministic only, no AI call
    FIND_MISSING_RECORDS    = 6, // deterministic only, no AI call
    GENERATE_QUEST_FIX      = 7, // uses AI, produces a stored proposal
    LIST_PROPOSALS          = 8, // deterministic only, no AI call
    APPROVE_PROPOSAL        = 9, // deterministic only, no AI call (writes to DB on approval)
    LIST_TEST_RESULTS       = 10 // deterministic only, no AI call
};

// A unit of work handed from the main thread (gossip handler) to the
// dedicated AI Quest Assistant worker thread. Never touch a Player* from
// the worker thread - only the fields copied out below.
struct AiQaRequest
{
    uint64      requestId    = 0;
    AiQaRequestType type     = AiQaRequestType::TEST_QUEST;
    uint64      playerGuid   = 0; // raw GUID as returned by Object::GetGUID() / consumed by ObjectAccessor::FindPlayer(uint64)
    uint32      accountId    = 0;
    uint32      securityLevel = 0; // AccountTypes value at submit time
    uint32      numericParam = 0;  // quest id / creature entry / gameobject entry / proposal id, depending on type
    std::string textParam;         // reserved for future free-text parameters (e.g. pasted external reference text); length-capped by the caller
};

// A unit of work handed back from the worker thread to the main thread.
// Resolved against a live Player* only inside World::Update(), never on
// the worker thread - see AiQuestAssistantMgr::ProcessResults().
struct AiQaResult
{
    uint64      requestId = 0;
    uint64      playerGuid = 0;
    bool        success = false;
    std::string message; // plain text, already formatted for chat output (may contain '\n')
};

// Categories mirrored 1:1 in ai_qa_test_results.category - see the Testing doc.
enum class AiQaTestCategory : uint8
{
    STATIC_DATABASE     = 0,
    SCRIPT_REGISTRATION = 1,
    INTEGRATION         = 2, // always reported NOT_PERFORMED in this version - see research doc limitation #3
    GAMEPLAY            = 3  // always reported NOT_PERFORMED in this version - see research doc limitation #3
};

enum class AiQaTestVerdict : uint8
{
    PASS         = 0,
    FAIL         = 1,
    INCONCLUSIVE = 2,
    NOT_PERFORMED = 3
};

enum class AiQaProposalStatus : uint8
{
    PENDING  = 0,
    APPROVED = 1,
    REJECTED = 2,
    APPLIED  = 3,
    FAILED   = 4 // validator or apply-time failure, never partially applied - see AiSqlChangeValidator
};

#endif
