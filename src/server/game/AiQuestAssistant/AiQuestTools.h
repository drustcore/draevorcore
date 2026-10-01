////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - deterministic, DB-backed analysis tools
//
// Every function here only reads from WorldDatabase (see
// docs/AI_QUEST_ASSISTANT_RESEARCH.md section 3 for the exact verified
// schema this is built against: quest_template, quest_template_objective,
// creature_queststarter/questender, gameobject_queststarter/questender,
// creature_template/creature, gameobject_template/gameobject, conditions,
// smart_scripts). All ids passed in are validated non-negative integers
// before they ever reach a query (see the gossip handler and
// AiSqlChangeValidator) - reads use WorldDatabase.PQuery with %u
// interpolation of already-validated integers, matching this codebase's
// own convention (e.g. cs_reload.cpp), rather than adding new
// PreparedStatement enum entries for read-only lookups. Writes (SQL apply)
// go through AiSqlChangeValidator + real PreparedStatement/SQLTransaction
// instead - see that file.
//
// This module never calls into ObjectMgr, never touches a Player*, and
// never inspects the C++ source tree (see research doc limitation #4 on
// why "find related scripts" only reports the DB-level ScriptName / has a
// SmartAI row for the entry, and never tries to grep source at runtime).
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_TOOLS_H
#define AI_QUEST_ASSISTANT_TOOLS_H

#include "Define.h"
#include "IAiProvider.h"
#include "AiQuestAssistantTypes.h"
#include <string>
#include <vector>

namespace AiQuestTools
{
    // Tool definitions handed to the AI provider (get_quest_info,
    // get_creature_info, get_gameobject_info, check_quest_database,
    // check_creature_spawn, check_gameobject_spawn, check_quest_conditions,
    // check_script_registration, find_missing_quest_records) plus the
    // terminal propose_quest_fix tool used to capture a structured fix.
    std::vector<AiToolDefinition> GetToolDefinitions();

    // Executes one of the read-only tools above by name with a raw JSON
    // object as input (as sent by the provider); returns a JSON object
    // (text) to send back as the tool_result. Never throws.
    // "propose_quest_fix" is intentionally NOT handled here - the caller
    // (AiQuestAssistantMgr) intercepts it directly, since it terminates the
    // loop and needs vaildation, not a generic DB read.
    std::string ExecuteTool(std::string const& name, std::string const& inputJson);

    // Deterministic, non-AI plain-text reports used directly by gossip menu
    // options that never call the AI provider (Test Quest, Find Quest
    // Problems, Analyze NPC, Analyze GameObject, Find Missing Records).
    std::string BuildQuestInfoReport(uint32 questId);
    std::string BuildCreatureInfoReport(uint32 creatureEntry);
    std::string BuildGameObjectInfoReport(uint32 gameObjectEntry);
    std::string BuildMissingRecordsReport(uint32 questId);

    // Runs the static-database + script-registration test categories for a
    // quest, writes one row to ai_qa_test_results, and returns a plain-text
    // report. outTestResultId receives the new row's id (0 on failure to
    // write). See docs/AI_QUEST_ASSISTANT_TESTING.md for what is and is not
    // covered ("Integration testing" and "Actual gameplay testing" are
    // always reported NOT_PERFORMED - see research doc limitation #3).
    std::string BuildQuestTestReport(uint32 questId, uint32 accountId, uint64& outTestResultId);

    std::string BuildTestResultsListReport(uint32 questId /* 0 = most recent across all quests */);
}

#endif
