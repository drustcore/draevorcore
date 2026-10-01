////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant NPC
//
// Gossip flow mirrors the project's own verified reference pattern in
// src/server/scripts/Examples/example_gossip_codebox.cpp (coded gossip
// items -> OnGossipSelectCode) and the GM-check convention already used in
// Custom/npc_custom.cpp (GetSession()->GetSecurity() against AccountTypes).
// See docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md and
// docs/AI_QUEST_ASSISTANT_SECURITY.md for the full design.
//
// This file only builds the menu and validates/forwards input - all actual
// logic lives in AiQuestAssistantMgr / AiQuestTools / AiSqlChangeValidator
// (src/server/game/AiQuestAssistant/), which is where the real DB reads,
// the AI provider call, and the SQL change pipeline are implemented.
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "Player.h"
#include "Chat.h"
#include "AiQuestAssistantMgr.h"
#include "AiQuestAssistantTypes.h"
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <cerrno>

namespace
{
    enum AiQaGossipAction : uint32
    {
        AIQA_ACTION_ANALYZE_QUEST = GOSSIP_ACTION_INFO_DEF + 1,
        AIQA_ACTION_TEST_QUEST,
        AIQA_ACTION_FIND_QUEST_PROBLEMS,
        AIQA_ACTION_ANALYZE_NPC,
        AIQA_ACTION_ANALYZE_GAMEOBJECT,
        AIQA_ACTION_FIND_MISSING_RECORDS,
        AIQA_ACTION_GENERATE_QUEST_FIX,
        AIQA_ACTION_LIST_PROPOSALS,
        AIQA_ACTION_APPROVE_PROPOSAL,
        AIQA_ACTION_LIST_TEST_RESULTS
    };

    uint32 const AIQA_GOSSIP_TEXT_ID = 900500; // see sql/update/world/2026_09_23_00_world_ai_quest_assistant_schema.sql

    // Rejects anything that is not a plain, bounded, non-negative integer -
    // no signs, no whitespace, no letters, no overlong strings - before the
    // value is used as a DB id or forwarded anywhere. See
    // docs/AI_QUEST_ASSISTANT_SECURITY.md "Input validation".
    bool ParseValidatedId(char const* code, uint32& outId)
    {
        if (!code)
            return false;

        size_t len = std::strlen(code);
        if (len == 0 || len > 10) // uint32max ("4294967295") is 10 digits
            return false;

        for (size_t i = 0; i < len; ++i)
            if (!std::isdigit((unsigned char)code[i]))
                return false;

        errno = 0;
        char* end = nullptr;
        unsigned long value = std::strtoul(code, &end, 10);
        if (errno == ERANGE || value > 0xFFFFFFFFul || end == code || *end != '\0')
            return false;

        outId = (uint32)value;
        return true;
    }
}

class npc_ai_quest_assistant : public CreatureScript
{
    public:
        npc_ai_quest_assistant() : CreatureScript("npc_ai_quest_assistant") { }

        bool OnGossipHello(Player* player, Creature* creature) override
        {
            player->PlayerTalkClass->ClearMenus();

            if (!player->GetSession() || player->GetSession()->GetSecurity() < sAiQuestAssistantMgr->GetMinSecurityLevelUse())
            {
                player->PlayerTalkClass->SendGossipMenu(AIQA_GOSSIP_TEXT_ID, creature->GetGUID());
                return true;
            }

            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Analyze Quest [AI] (enter quest ID)", GOSSIP_SENDER_MAIN, AIQA_ACTION_ANALYZE_QUEST, "", 0, true);
            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Test Quest (enter quest ID)", GOSSIP_SENDER_MAIN, AIQA_ACTION_TEST_QUEST, "", 0, true);
            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Find Quest Problems (enter quest ID)", GOSSIP_SENDER_MAIN, AIQA_ACTION_FIND_QUEST_PROBLEMS, "", 0, true);
            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Analyze NPC (enter creature entry)", GOSSIP_SENDER_MAIN, AIQA_ACTION_ANALYZE_NPC, "", 0, true);
            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Analyze GameObject (enter GameObject entry)", GOSSIP_SENDER_MAIN, AIQA_ACTION_ANALYZE_GAMEOBJECT, "", 0, true);
            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Find Missing Database Records (enter quest ID)", GOSSIP_SENDER_MAIN, AIQA_ACTION_FIND_MISSING_RECORDS, "", 0, true);
            player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Generate Quest Fix [AI] (enter quest ID)", GOSSIP_SENDER_MAIN, AIQA_ACTION_GENERATE_QUEST_FIX, "", 0, true);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Review Proposed SQL Changes", GOSSIP_SENDER_MAIN, AIQA_ACTION_LIST_PROPOSALS);

            if (player->GetSession()->GetSecurity() >= sAiQuestAssistantMgr->GetMinSecurityLevelApply())
                player->ADD_GOSSIP_ITEM_EXTENDED(GOSSIP_ICON_CHAT, "Approve Proposal (enter proposal ID)", GOSSIP_SENDER_MAIN, AIQA_ACTION_APPROVE_PROPOSAL, "", 0, true);

            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "View Previous Test Results", GOSSIP_SENDER_MAIN, AIQA_ACTION_LIST_TEST_RESULTS);

            player->PlayerTalkClass->SendGossipMenu(AIQA_GOSSIP_TEXT_ID, creature->GetGUID());
            return true;
        }

        bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 sender, uint32 action) override
        {
            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();

            if (sender != GOSSIP_SENDER_MAIN)
                return false;

            AiQaRequestType type;
            if (action == AIQA_ACTION_LIST_PROPOSALS)
                type = AiQaRequestType::LIST_PROPOSALS;
            else if (action == AIQA_ACTION_LIST_TEST_RESULTS)
                type = AiQaRequestType::LIST_TEST_RESULTS;
            else
                return false; // every other action is a coded (text-input) item, handled in OnGossipSelectCode

            std::string response = sAiQuestAssistantMgr->HandleRequest(type, player, 0);
            ChatHandler(player->GetSession()).SendSysMessage(response.c_str());
            return true;
        }

        bool OnGossipSelectCode(Player* player, Creature* /*creature*/, uint32 sender, uint32 action, char const* code) override
        {
            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();

            if (sender != GOSSIP_SENDER_MAIN)
                return false;

            uint32 id = 0;
            if (!ParseValidatedId(code, id))
            {
                ChatHandler(player->GetSession()).SendSysMessage("Invalid input: please enter a plain positive whole number only.");
                return true;
            }

            AiQaRequestType type;
            switch (action)
            {
                case AIQA_ACTION_ANALYZE_QUEST:        type = AiQaRequestType::ANALYZE_QUEST; break;
                case AIQA_ACTION_TEST_QUEST:           type = AiQaRequestType::TEST_QUEST; break;
                case AIQA_ACTION_FIND_QUEST_PROBLEMS:  type = AiQaRequestType::FIND_QUEST_PROBLEMS; break;
                case AIQA_ACTION_ANALYZE_NPC:          type = AiQaRequestType::ANALYZE_NPC; break;
                case AIQA_ACTION_ANALYZE_GAMEOBJECT:   type = AiQaRequestType::ANALYZE_GAMEOBJECT; break;
                case AIQA_ACTION_FIND_MISSING_RECORDS: type = AiQaRequestType::FIND_MISSING_RECORDS; break;
                case AIQA_ACTION_GENERATE_QUEST_FIX:   type = AiQaRequestType::GENERATE_QUEST_FIX; break;
                case AIQA_ACTION_APPROVE_PROPOSAL:     type = AiQaRequestType::APPROVE_PROPOSAL; break;
                default:
                    return false;
            }

            std::string response = sAiQuestAssistantMgr->HandleRequest(type, player, id);
            ChatHandler(player->GetSession()).SendSysMessage(response.c_str());
            return true;
        }
};

void AddSC_npc_ai_quest_assistant()
{
    new npc_ai_quest_assistant();
}
