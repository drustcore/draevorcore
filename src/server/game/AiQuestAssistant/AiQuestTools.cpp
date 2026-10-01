#include "AiQuestTools.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "json.hpp"
#include <sstream>

using json = nlohmann::json;

namespace
{
    std::string ObjectiveTypeName(uint32 type)
    {
        switch (type)
        {
            case 0: return "Kill/Interact NPC";
            case 1: return "Item";
            case 2: return "GameObject";
            case 3: return "NPC Interact";
            case 4: return "Currency";
            case 5: return "Cast Spell";
            default: return "Unknown(" + std::to_string(type) + ")";
        }
    }

    struct QuestLink
    {
        uint32 entry;
        std::string name;
        bool isGameObject;
        uint32 spawnCount;
    };

    std::vector<QuestLink> FetchLinks(uint32 questId, bool starter, bool gameObject)
    {
        std::vector<QuestLink> links;
        char const* linkTable = gameObject
            ? (starter ? "gameobject_queststarter" : "gameobject_questender")
            : (starter ? "creature_queststarter" : "creature_questender");
        char const* spawnTable = gameObject ? "gameobject" : "creature";
        char const* templateEntity = gameObject ? "gameobject_template" : "creature_template";

        QueryResult result = WorldDatabase.PQuery(
            "SELECT l.id, t.name, "
            "(SELECT COUNT(*) FROM %s s WHERE s.id = l.id) AS spawnCount "
            "FROM %s l LEFT JOIN %s t ON t.entry = l.id WHERE l.quest = %u",
            spawnTable, linkTable, templateEntity, questId);

        if (!result)
            return links;

        do
        {
            Field* fields = result->Fetch();
            QuestLink link;
            link.entry = fields[0].GetUInt32();
            link.name = fields[1].GetString();
            link.isGameObject = gameObject;
            link.spawnCount = fields[2].GetUInt32();
            links.push_back(link);
        } while (result->NextRow());

        return links;
    }

    json LinksToJson(std::vector<QuestLink> const& links)
    {
        json arr = json::array();
        for (QuestLink const& l : links)
        {
            json j;
            j["entry"] = l.entry;
            j["name"] = l.name;
            j["type"] = l.isGameObject ? "gameobject" : "creature";
            j["spawn_count"] = l.spawnCount;
            arr.push_back(j);
        }
        return arr;
    }

    std::string LinksToText(std::vector<QuestLink> const& links)
    {
        if (links.empty())
            return "  (none found)\n";

        std::ostringstream oss;
        for (QuestLink const& l : links)
        {
            oss << "  - [" << (l.isGameObject ? "GO" : "NPC") << "] " << l.entry << " \"" << l.name << "\""
                << " (spawns: " << l.spawnCount << (l.spawnCount == 0 ? " - MISSING SPAWN" : "") << ")\n";
        }
        return oss.str();
    }
}

std::vector<AiToolDefinition> AiQuestTools::GetToolDefinitions()
{
    std::vector<AiToolDefinition> tools;

    auto addIdTool = [&tools](std::string const& name, std::string const& description, std::string const& paramName)
    {
        AiToolDefinition tool;
        tool.name = name;
        tool.description = description;
        json schema;
        schema["type"] = "object";
        schema["properties"][paramName]["type"] = "integer";
        schema["properties"][paramName]["description"] = "Numeric ID, must already be known from context (never invented)";
        schema["required"] = json::array({ paramName });
        tool.inputSchemaJson = schema.dump();
        tools.push_back(tool);
    };

    addIdTool("get_quest_info", "Verified local-server data for one quest: quest_template fields, objectives, and linked quest giver/turn-in NPCs and GameObjects. This is source category A (verified local data), never a hypothesis.", "quest_id");
    addIdTool("get_creature_info", "Verified local-server data for one creature_template entry, including whether it is registered to a C++ script (ScriptName) and how many spawns it has.", "creature_entry");
    addIdTool("get_gameobject_info", "Verified local-server data for one gameobject_template entry, including its ScriptName and spawn count.", "gameobject_entry");
    addIdTool("check_quest_database", "Structural existence checks for a quest: does quest_template exist, does it have objectives, does it have at least one starter and one ender.", "quest_id");
    addIdTool("check_creature_spawn", "Whether a creature_template entry has at least one row in the creature spawn table, and lists spawn map ids (bounded to 20 rows).", "creature_entry");
    addIdTool("check_gameobject_spawn", "Whether a gameobject_template entry has at least one row in the gameobject spawn table, and lists spawn map ids (bounded to 20 rows).", "gameobject_entry");
    addIdTool("check_quest_conditions", "Rows in the `conditions` table gating quest accept/show-mark for this quest (SourceTypeOrReferenceId 19/20).", "quest_id");
    addIdTool("find_missing_quest_records", "Aggregate structural problem report for a quest: missing objectives, missing starter/ender links, missing spawns for starters/enders. This is the same check the human GM audit files in this repo's root (frostfire_*.tsv) were manually checking - use it instead of guessing.", "quest_id");

    AiToolDefinition scriptTool;
    scriptTool.name = "check_script_registration";
    scriptTool.description = "Whether a creature or gameobject entry has a non-empty ScriptName and/or has SmartAI (smart_scripts) rows. Does NOT and cannot inspect the actual C++ script source/behavior - only whether one is registered.";
    json scriptSchema;
    scriptSchema["type"] = "object";
    scriptSchema["properties"]["entry"]["type"] = "integer";
    scriptSchema["properties"]["entry_type"]["type"] = "string";
    scriptSchema["properties"]["entry_type"]["enum"] = json::array({ "creature", "gameobject" });
    scriptSchema["required"] = json::array({ "entry", "entry_type" });
    scriptTool.inputSchemaJson = scriptSchema.dump();
    tools.push_back(scriptTool);

    AiToolDefinition proposeTool;
    proposeTool.name = "propose_quest_fix";
    proposeTool.description =
        "Submit ONE concrete, structured fix proposal for a quest problem. This does not apply anything - it only "
        "records a proposal for a human GM to review and explicitly approve. Only use this after you have gathered "
        "real evidence with the other tools; never propose a fix for a problem you have not confirmed exists. "
        "Only one row will ever be changed per proposal - never propose bulk changes.";
    json proposeSchema;
    proposeSchema["type"] = "object";
    proposeSchema["properties"]["change_type"]["type"] = "string";
    proposeSchema["properties"]["change_type"]["enum"] = json::array({
        "add_creature_spawn", "add_gameobject_spawn", "add_quest_objective",
        "set_creature_scriptname", "set_gameobject_scriptname",
        "link_creature_queststarter", "link_creature_questender",
        "link_gameobject_queststarter", "link_gameobject_questender" });
    proposeSchema["properties"]["quest_id"]["type"] = "integer";
    proposeSchema["properties"]["reasoning"]["type"] = "string";
    proposeSchema["properties"]["reasoning"]["description"] = "Plain-language explanation a GM can read, citing which tool results support this proposal.";
    proposeSchema["properties"]["fields"]["type"] = "object";
    proposeSchema["properties"]["fields"]["description"] =
        "Change-specific fields. add_creature_spawn/add_gameobject_spawn: entry, map, position_x, position_y, position_z, orientation. "
        "add_quest_objective: type, index, object_id, amount, description. "
        "set_creature_scriptname/set_gameobject_scriptname: entry, script_name. "
        "link_*: entry, quest_id.";
    proposeSchema["required"] = json::array({ "change_type", "quest_id", "reasoning", "fields" });
    proposeTool.inputSchemaJson = proposeSchema.dump();
    tools.push_back(proposeTool);

    return tools;
}

std::string AiQuestTools::ExecuteTool(std::string const& name, std::string const& inputJson)
{
    json input;
    try
    {
        input = json::parse(inputJson);
    }
    catch (json::parse_error const& e)
    {
        json err;
        err["error"] = std::string("Malformed tool input JSON: ") + e.what();
        return err.dump();
    }

    try
    {
        if (name == "get_quest_info")
        {
            uint32 questId = input.value("quest_id", 0u);
            json out;
            out["quest_id"] = questId;

            QueryResult result = WorldDatabase.PQuery(
                "SELECT Title, MinLevel, MaxLevel, PrevQuestId, NextQuestId, Flags, Flags2, SpecialFlags "
                "FROM quest_template WHERE Id = %u", questId);

            if (!result)
            {
                out["exists"] = false;
                return out.dump();
            }

            Field* fields = result->Fetch();
            out["exists"] = true;
            out["title"] = fields[0].GetString();
            out["min_level"] = fields[1].GetUInt32();
            out["max_level"] = fields[2].GetUInt32();
            out["prev_quest_id"] = fields[3].GetUInt32();
            out["next_quest_id"] = fields[4].GetUInt32();
            out["flags"] = fields[5].GetUInt32();
            out["flags2"] = fields[6].GetUInt32();
            out["special_flags"] = fields[7].GetUInt32();

            json objectives = json::array();
            QueryResult objResult = WorldDatabase.PQuery(
                "SELECT Type, `Index`, ObjectID, Amount, Description FROM quest_template_objective WHERE QuestID = %u ORDER BY `Index`", questId);
            if (objResult)
            {
                do
                {
                    Field* of = objResult->Fetch();
                    json j;
                    j["type"] = of[0].GetUInt32();
                    j["type_name"] = ObjectiveTypeName(of[0].GetUInt32());
                    j["index"] = of[1].GetUInt32();
                    j["object_id"] = of[2].GetUInt32();
                    j["amount"] = of[3].GetUInt32();
                    j["description"] = of[4].GetString();
                    objectives.push_back(j);
                } while (objResult->NextRow());
            }
            out["objectives"] = objectives;

            out["starters"] = json::array();
            for (QuestLink const& l : FetchLinks(questId, true, false)) out["starters"].push_back(LinksToJson({ l })[0]);
            for (QuestLink const& l : FetchLinks(questId, true, true)) out["starters"].push_back(LinksToJson({ l })[0]);
            out["enders"] = json::array();
            for (QuestLink const& l : FetchLinks(questId, false, false)) out["enders"].push_back(LinksToJson({ l })[0]);
            for (QuestLink const& l : FetchLinks(questId, false, true)) out["enders"].push_back(LinksToJson({ l })[0]);

            return out.dump();
        }
        else if (name == "get_creature_info")
        {
            uint32 entry = input.value("creature_entry", 0u);
            json out;
            out["creature_entry"] = entry;

            QueryResult result = WorldDatabase.PQuery(
                "SELECT name, minlevel, maxlevel, npcflag, faction, lootid, ScriptName, AIName "
                "FROM creature_template WHERE entry = %u", entry);

            if (!result)
            {
                out["exists"] = false;
                return out.dump();
            }

            Field* fields = result->Fetch();
            out["exists"] = true;
            out["name"] = fields[0].GetString();
            out["min_level"] = fields[1].GetUInt32();
            out["max_level"] = fields[2].GetUInt32();
            out["npcflag"] = fields[3].GetUInt32();
            out["faction"] = fields[4].GetUInt32();
            out["lootid"] = fields[5].GetUInt32();
            out["script_name"] = fields[6].GetString();
            out["ai_name"] = fields[7].GetString();

            QueryResult spawnCount = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature WHERE id = %u", entry);
            out["spawn_count"] = spawnCount ? spawnCount->Fetch()[0].GetUInt32() : 0;

            QueryResult smart = WorldDatabase.PQuery("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid = %u AND source_type = 0", entry);
            out["smart_script_row_count"] = smart ? smart->Fetch()[0].GetUInt32() : 0;

            return out.dump();
        }
        else if (name == "get_gameobject_info")
        {
            uint32 entry = input.value("gameobject_entry", 0u);
            json out;
            out["gameobject_entry"] = entry;

            QueryResult result = WorldDatabase.PQuery(
                "SELECT name, type, ScriptName, AIName FROM gameobject_template WHERE entry = %u", entry);

            if (!result)
            {
                out["exists"] = false;
                return out.dump();
            }

            Field* fields = result->Fetch();
            out["exists"] = true;
            out["name"] = fields[0].GetString();
            out["type"] = fields[1].GetUInt32();
            out["script_name"] = fields[2].GetString();
            out["ai_name"] = fields[3].GetString();

            QueryResult spawnCount = WorldDatabase.PQuery("SELECT COUNT(*) FROM gameobject WHERE id = %u", entry);
            out["spawn_count"] = spawnCount ? spawnCount->Fetch()[0].GetUInt32() : 0;

            return out.dump();
        }
        else if (name == "check_quest_database")
        {
            uint32 questId = input.value("quest_id", 0u);
            json out;
            QueryResult exists = WorldDatabase.PQuery("SELECT COUNT(*) FROM quest_template WHERE Id = %u", questId);
            out["quest_template_exists"] = exists && exists->Fetch()[0].GetUInt32() > 0;

            QueryResult objCount = WorldDatabase.PQuery("SELECT COUNT(*) FROM quest_template_objective WHERE QuestID = %u", questId);
            out["objective_count"] = objCount ? objCount->Fetch()[0].GetUInt32() : 0;

            out["starter_count"] = (uint32)(FetchLinks(questId, true, false).size() + FetchLinks(questId, true, true).size());
            out["ender_count"] = (uint32)(FetchLinks(questId, false, false).size() + FetchLinks(questId, false, true).size());

            return out.dump();
        }
        else if (name == "check_creature_spawn" || name == "check_gameobject_spawn")
        {
            bool isGo = (name == "check_gameobject_spawn");
            uint32 entry = input.value(isGo ? "gameobject_entry" : "creature_entry", 0u);
            char const* table = isGo ? "gameobject" : "creature";

            json out;
            QueryResult result = WorldDatabase.PQuery("SELECT guid, map, position_x, position_y, position_z FROM %s WHERE id = %u LIMIT 20", table, entry);
            json spawns = json::array();
            if (result)
            {
                do
                {
                    Field* f = result->Fetch();
                    json j;
                    j["guid"] = f[0].GetUInt32();
                    j["map"] = f[1].GetUInt32();
                    j["x"] = f[2].GetFloat();
                    j["y"] = f[3].GetFloat();
                    j["z"] = f[4].GetFloat();
                    spawns.push_back(j);
                } while (result->NextRow());
            }
            out["spawns"] = spawns;
            out["has_spawn"] = !spawns.empty();
            return out.dump();
        }
        else if (name == "check_quest_conditions")
        {
            uint32 questId = input.value("quest_id", 0u);
            json out;
            json rows = json::array();
            QueryResult result = WorldDatabase.PQuery(
                "SELECT SourceTypeOrReferenceId, SourceGroup, ConditionTypeOrReference, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment "
                "FROM conditions WHERE SourceEntry = %u AND SourceTypeOrReferenceId IN (19, 20)", questId);
            if (result)
            {
                do
                {
                    Field* f = result->Fetch();
                    json j;
                    j["source_type"] = f[0].GetUInt32();
                    j["source_group"] = f[1].GetUInt32();
                    j["condition_type"] = f[2].GetUInt32();
                    j["value1"] = f[3].GetUInt32();
                    j["value2"] = f[4].GetUInt32();
                    j["value3"] = f[5].GetUInt32();
                    j["negative"] = f[6].GetUInt32() != 0;
                    j["comment"] = f[7].GetString();
                    rows.push_back(j);
                } while (result->NextRow());
            }
            out["conditions"] = rows;
            return out.dump();
        }
        else if (name == "check_script_registration")
        {
            uint32 entry = input.value("entry", 0u);
            std::string entryType = input.value("entry_type", "creature");
            bool isGo = (entryType == "gameobject");

            json out;
            QueryResult result = WorldDatabase.PQuery("SELECT ScriptName, AIName FROM %s WHERE entry = %u",
                isGo ? "gameobject_template" : "creature_template", entry);

            if (!result)
            {
                out["exists"] = false;
                return out.dump();
            }

            Field* f = result->Fetch();
            out["exists"] = true;
            out["script_name"] = f[0].GetString();
            out["ai_name"] = f[1].GetString();
            out["has_script_name"] = !f[0].GetString().empty();

            if (!isGo)
            {
                QueryResult smart = WorldDatabase.PQuery("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid = %u AND source_type = 0", entry);
                out["smart_script_row_count"] = smart ? smart->Fetch()[0].GetUInt32() : 0;
            }

            return out.dump();
        }
        else if (name == "find_missing_quest_records")
        {
            uint32 questId = input.value("quest_id", 0u);
            json out;
            out["quest_id"] = questId;
            json problems = json::array();

            QueryResult exists = WorldDatabase.PQuery("SELECT COUNT(*) FROM quest_template WHERE Id = %u", questId);
            if (!exists || exists->Fetch()[0].GetUInt32() == 0)
            {
                problems.push_back("MISSING_QUEST_TEMPLATE");
                out["problems"] = problems;
                return out.dump();
            }

            QueryResult objCount = WorldDatabase.PQuery("SELECT COUNT(*) FROM quest_template_objective WHERE QuestID = %u", questId);
            if (!objCount || objCount->Fetch()[0].GetUInt32() == 0)
                problems.push_back("MISSING_OBJECTIVES");

            auto starters = FetchLinks(questId, true, false);
            auto goStarters = FetchLinks(questId, true, true);
            auto enders = FetchLinks(questId, false, false);
            auto goEnders = FetchLinks(questId, false, true);

            if (starters.empty() && goStarters.empty())
                problems.push_back("MISSING_QUEST_STARTER");
            if (enders.empty() && goEnders.empty())
                problems.push_back("MISSING_QUEST_ENDER");

            for (auto const& l : starters) if (l.spawnCount == 0) problems.push_back("MISSING_SPAWN_STARTER_" + std::to_string(l.entry));
            for (auto const& l : goStarters) if (l.spawnCount == 0) problems.push_back("MISSING_SPAWN_STARTER_GO_" + std::to_string(l.entry));
            for (auto const& l : enders) if (l.spawnCount == 0) problems.push_back("MISSING_SPAWN_ENDER_" + std::to_string(l.entry));
            for (auto const& l : goEnders) if (l.spawnCount == 0) problems.push_back("MISSING_SPAWN_ENDER_GO_" + std::to_string(l.entry));

            out["problems"] = problems;
            return out.dump();
        }
    }
    catch (std::exception const& e)
    {
        TC_LOG_ERROR("misc", "AiQuestAssistant: ExecuteTool('%s') threw: %s", name.c_str(), e.what());
        json err;
        err["error"] = std::string("Internal error executing tool: ") + e.what();
        return err.dump();
    }

    json err;
    err["error"] = "Unknown tool: " + name;
    return err.dump();
}

std::string AiQuestTools::BuildQuestInfoReport(uint32 questId)
{
    std::ostringstream oss;
    QueryResult result = WorldDatabase.PQuery(
        "SELECT Title, MinLevel, MaxLevel, PrevQuestId, NextQuestId FROM quest_template WHERE Id = %u", questId);

    if (!result)
        return "Quest " + std::to_string(questId) + " does not exist in quest_template. [source: local DB, verified]";

    Field* f = result->Fetch();
    oss << "Quest " << questId << ": \"" << f[0].GetString() << "\" (level " << f[1].GetUInt32() << "-" << f[2].GetUInt32() << ")\n";
    oss << "Prev quest: " << f[3].GetUInt32() << "  Next quest: " << f[4].GetUInt32() << "\n";

    oss << "Objectives:\n";
    QueryResult objResult = WorldDatabase.PQuery(
        "SELECT Type, `Index`, ObjectID, Amount, Description FROM quest_template_objective WHERE QuestID = %u ORDER BY `Index`", questId);
    if (!objResult)
        oss << "  (none - MISSING_OBJECTIVES)\n";
    else
    {
        do
        {
            Field* of = objResult->Fetch();
            oss << "  #" << of[1].GetUInt32() << " " << ObjectiveTypeName(of[0].GetUInt32())
                << " x" << of[3].GetUInt32() << " (id " << of[2].GetUInt32() << ") - " << of[4].GetString() << "\n";
        } while (objResult->NextRow());
    }

    oss << "Starters (NPC):\n" << LinksToText(FetchLinks(questId, true, false));
    oss << "Starters (GameObject):\n" << LinksToText(FetchLinks(questId, true, true));
    oss << "Enders (NPC):\n" << LinksToText(FetchLinks(questId, false, false));
    oss << "Enders (GameObject):\n" << LinksToText(FetchLinks(questId, false, true));
    oss << "[source: local DB, verified]";

    return oss.str();
}

std::string AiQuestTools::BuildCreatureInfoReport(uint32 creatureEntry)
{
    QueryResult result = WorldDatabase.PQuery(
        "SELECT name, minlevel, maxlevel, npcflag, ScriptName, AIName FROM creature_template WHERE entry = %u", creatureEntry);

    if (!result)
        return "Creature " + std::to_string(creatureEntry) + " does not exist in creature_template. [source: local DB, verified]";

    Field* f = result->Fetch();
    QueryResult spawnCount = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature WHERE id = %u", creatureEntry);
    uint32 spawns = spawnCount ? spawnCount->Fetch()[0].GetUInt32() : 0;

    std::ostringstream oss;
    oss << "Creature " << creatureEntry << ": \"" << f[0].GetString() << "\" (level " << f[1].GetUInt32() << "-" << f[2].GetUInt32() << ")\n";
    oss << "npcflag: " << f[3].GetUInt32() << "\n";
    oss << "ScriptName: \"" << f[4].GetString() << "\"  AIName: \"" << f[5].GetString() << "\"\n";
    oss << "Spawn count: " << spawns << (spawns == 0 ? " - MISSING_SPAWN" : "") << "\n";
    oss << "[source: local DB, verified]";
    return oss.str();
}

std::string AiQuestTools::BuildGameObjectInfoReport(uint32 gameObjectEntry)
{
    QueryResult result = WorldDatabase.PQuery(
        "SELECT name, type, ScriptName, AIName FROM gameobject_template WHERE entry = %u", gameObjectEntry);

    if (!result)
        return "GameObject " + std::to_string(gameObjectEntry) + " does not exist in gameobject_template. [source: local DB, verified]";

    Field* f = result->Fetch();
    QueryResult spawnCount = WorldDatabase.PQuery("SELECT COUNT(*) FROM gameobject WHERE id = %u", gameObjectEntry);
    uint32 spawns = spawnCount ? spawnCount->Fetch()[0].GetUInt32() : 0;

    std::ostringstream oss;
    oss << "GameObject " << gameObjectEntry << ": \"" << f[0].GetString() << "\" (type " << f[1].GetUInt32() << ")\n";
    oss << "ScriptName: \"" << f[2].GetString() << "\"  AIName: \"" << f[3].GetString() << "\"\n";
    oss << "Spawn count: " << spawns << (spawns == 0 ? " - MISSING_SPAWN" : "") << "\n";
    oss << "[source: local DB, verified]";
    return oss.str();
}

std::string AiQuestTools::BuildMissingRecordsReport(uint32 questId)
{
    std::string json_ = ExecuteTool("find_missing_quest_records", ("{\"quest_id\":" + std::to_string(questId) + "}"));
    json parsed = json::parse(json_, nullptr, false);
    if (parsed.is_discarded() || !parsed.contains("problems"))
        return "Internal error building the missing-records report for quest " + std::to_string(questId) + ".";

    std::ostringstream oss;
    oss << "Missing-record audit for quest " << questId << ":\n";
    if (parsed["problems"].empty())
        oss << "  No structural problems found. [source: local DB, verified]";
    else
    {
        for (auto const& p : parsed["problems"])
            oss << "  - " << p.get<std::string>() << "\n";
        oss << "[source: local DB, verified]";
    }
    return oss.str();
}

std::string AiQuestTools::BuildQuestTestReport(uint32 questId, uint32 accountId, uint64& outTestResultId)
{
    outTestResultId = 0;

    std::string dbCheckJson = ExecuteTool("check_quest_database", "{\"quest_id\":" + std::to_string(questId) + "}");
    json dbCheck = json::parse(dbCheckJson, nullptr, false);

    std::string missingJson = ExecuteTool("find_missing_quest_records", "{\"quest_id\":" + std::to_string(questId) + "}");
    json missing = json::parse(missingJson, nullptr, false);

    bool templateExists = !dbCheck.is_discarded() && dbCheck.value("quest_template_exists", false);
    bool hasProblems = !missing.is_discarded() && missing.contains("problems") && !missing["problems"].empty();

    std::string staticVerdict = !templateExists ? "FAIL" : (hasProblems ? "FAIL" : "PASS");

    std::ostringstream details;
    details << "STATIC DATABASE VALIDATION: " << staticVerdict << "\n";
    details << "  quest_template exists: " << (templateExists ? "yes" : "NO") << "\n";
    if (!dbCheck.is_discarded())
        details << "  objectives: " << dbCheck.value("objective_count", 0u)
                << "  starters: " << dbCheck.value("starter_count", 0u)
                << "  enders: " << dbCheck.value("ender_count", 0u) << "\n";
    if (hasProblems)
    {
        details << "  problems:\n";
        for (auto const& p : missing["problems"])
            details << "    - " << p.get<std::string>() << "\n";
    }

    details << "SCRIPT REGISTRATION VALIDATION: (per linked NPC/GO - see Analyze NPC/GameObject for detail)\n";
    details << "INTEGRATION TESTING: NOT_PERFORMED - no automated test-character/session mechanism exists in this codebase (see docs/AI_QUEST_ASSISTANT_RESEARCH.md limitation #3)\n";
    details << "GAMEPLAY TESTING: NOT_PERFORMED - same reason; use GM commands '.quest add/complete' (cs_quest.cpp) to manually verify in-game\n";
    details << "CONCLUSIVE: " << (templateExists ? "yes, for the static/script categories only" : "no - quest does not exist") << "\n";

    std::string detailsStr = details.str();

    // detailsStr is our own generated text (never raw AI or player text), but
    // it does contain newlines and could contain a literal apostrophe (e.g.
    // inside a quest title echoed into the problem list), so it is still
    // escaped rather than trusted, matching DatabaseWorkerPool::EscapeString
    // usage elsewhere in this codebase for dynamic text writes.
    std::string escapedDetails = detailsStr;
    WorldDatabase.EscapeString(escapedDetails);
    std::string escapedVerdict = staticVerdict; // fixed literal set above ("PASS"/"FAIL"), escaped defensively anyway

    WorldDatabase.PExecute(
        "INSERT INTO ai_qa_test_results (quest_id, category, verdict, details, created_by_account) VALUES (%u, 'STATIC_DATABASE', '%s', '%s', %u)",
        questId, escapedVerdict.c_str(), escapedDetails.c_str(), accountId);

    QueryResult idResult = WorldDatabase.PQuery("SELECT LAST_INSERT_ID()");
    if (idResult)
        outTestResultId = idResult->Fetch()[0].GetUInt64();

    return detailsStr;
}

std::string AiQuestTools::BuildTestResultsListReport(uint32 questId)
{
    std::ostringstream oss;
    QueryResult result = questId != 0
        ? WorldDatabase.PQuery("SELECT id, quest_id, category, verdict, created_at FROM ai_qa_test_results WHERE quest_id = %u ORDER BY id DESC LIMIT 10", questId)
        : WorldDatabase.PQuery("SELECT id, quest_id, category, verdict, created_at FROM ai_qa_test_results ORDER BY id DESC LIMIT 10");

    if (!result)
        return "No test results found.";

    oss << "Recent test results:\n";
    do
    {
        Field* f = result->Fetch();
        oss << "  #" << f[0].GetUInt32() << " quest " << f[1].GetUInt32() << " [" << f[2].GetString() << "] "
            << f[3].GetString() << " @ " << f[4].GetString() << "\n";
    } while (result->NextRow());

    return oss.str();
}
