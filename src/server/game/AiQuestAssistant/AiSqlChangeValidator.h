////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - controlled SQL change pipeline
//
// This is the ONLY place in the AI Quest Assistant that ever writes to a
// game-content table (creature, gameobject, creature_template,
// gameobject_template, quest_template_objective, creature_queststarter/
// questender, gameobject_queststarter/questender). It never accepts or
// executes raw SQL text produced by the AI - only a narrow, whitelisted
// "change_type" + typed fields structure (see AiQuestTools::propose_quest_fix
// schema), which is validated here field by field before anything is
// touched. Every field is range/type/existence-checked; every write is a
// single row; every applied change is written inside the same
// SQLTransaction as its own ai_qa_audit_log row, so there is never an
// applied change without an audit record. See
// docs/AI_QUEST_ASSISTANT_SECURITY.md "SQL change pipeline" for the full
// threat model this implements.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_SQL_CHANGE_VALIDATOR_H
#define AI_QUEST_ASSISTANT_SQL_CHANGE_VALIDATOR_H

#include "Define.h"
#include <string>

namespace AiSqlChangeValidator
{
    struct ValidationResult
    {
        bool valid = false;
        std::string error;              // set only when valid == false
        std::string humanReadableSql;   // for GM review display ONLY - never executed as text, see Apply()
    };

    // Validates a proposed change (as produced by the propose_quest_fix
    // tool). Only performs read-only existence checks against WorldDatabase
    // (e.g. "does this creature entry exist"); never writes anything.
    ValidationResult Validate(std::string const& changeType, uint32 questId, std::string const& fieldsJson);

    // Re-validates (defense in depth - the DB row may have changed between
    // propose time and approve time) and then applies a PENDING proposal
    // already stored in ai_qa_proposals, inside one SQLTransaction that also
    // writes the ai_qa_audit_log row. Sets ai_qa_proposals.status to APPLIED
    // on success or FAILED on failure - never leaves it PENDING after this
    // call returns. Returns true on success.
    bool ApplyProposal(uint32 proposalId, uint32 approvingAccountId, std::string& outError);
}

#endif
