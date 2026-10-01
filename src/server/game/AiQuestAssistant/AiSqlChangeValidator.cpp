#include "AiSqlChangeValidator.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "json.hpp"
#include <sstream>
#include <cmath>
#include <cctype>

using json = nlohmann::json;

namespace
{
    bool ExistsInTable(char const* table, char const* column, uint32 value)
    {
        QueryResult r = WorldDatabase.PQuery("SELECT COUNT(*) FROM %s WHERE %s = %u", table, column, value);
        return r && r->Fetch()[0].GetUInt32() > 0;
    }

    bool IsValidIdentifier(std::string const& s, size_t maxLen)
    {
        if (s.empty() || s.size() > maxLen)
            return false;
        for (char c : s)
            if (!(std::isalnum((unsigned char)c) || c == '_'))
                return false;
        return true;
    }

    bool IsFiniteFloat(double v, double maxAbs)
    {
        return std::isfinite(v) && std::fabs(v) <= maxAbs;
    }

    // Fields that are validated (type/range/existence) but not restricted to
    // an identifier charset - only 'description' today - still need SQL
    // escaping before they are embedded in any generated SQL text, whether
    // for display (humanReadableSql) or for the real Apply() statement.
    std::string Escaped(std::string s)
    {
        WorldDatabase.EscapeString(s);
        return s;
    }
}

AiSqlChangeValidator::ValidationResult AiSqlChangeValidator::Validate(std::string const& changeType, uint32 questId, std::string const& fieldsJson)
{
    ValidationResult result;

    json fields;
    try
    {
        fields = json::parse(fieldsJson);
    }
    catch (json::parse_error const& e)
    {
        result.error = std::string("Malformed fields JSON: ") + e.what();
        return result;
    }

    if (!fields.is_object())
    {
        result.error = "fields must be a JSON object";
        return result;
    }

    if (!ExistsInTable("quest_template", "Id", questId))
    {
        result.error = "quest_id " + std::to_string(questId) + " does not exist in quest_template";
        return result;
    }

    auto getU32 = [&](char const* key, bool& ok) -> uint32
    {
        ok = fields.contains(key) && fields[key].is_number_unsigned();
        return ok ? fields[key].get<uint32>() : 0u;
    };
    auto getFloat = [&](char const* key, bool& ok) -> float
    {
        ok = fields.contains(key) && fields[key].is_number();
        return ok ? fields[key].get<float>() : 0.0f;
    };
    auto getStr = [&](char const* key, bool& ok) -> std::string
    {
        ok = fields.contains(key) && fields[key].is_string();
        return ok ? fields[key].get<std::string>() : std::string();
    };

    if (changeType == "add_creature_spawn" || changeType == "add_gameobject_spawn")
    {
        bool isGo = (changeType == "add_gameobject_spawn");
        char const* templateTable = isGo ? "gameobject_template" : "creature_template";

        bool ok = true, tmpOk;
        uint32 entry = getU32("entry", tmpOk); ok &= tmpOk;
        uint32 map = getU32("map", tmpOk); ok &= tmpOk;
        float x = getFloat("position_x", tmpOk); ok &= tmpOk;
        float y = getFloat("position_y", tmpOk); ok &= tmpOk;
        float z = getFloat("position_z", tmpOk); ok &= tmpOk;
        float o = getFloat("orientation", tmpOk); ok &= tmpOk;

        if (!ok)
        {
            result.error = "add_*_spawn requires integer 'entry', 'map' and numeric position_x/position_y/position_z/orientation";
            return result;
        }
        if (entry == 0 || !ExistsInTable(templateTable, "entry", entry))
        {
            result.error = "entry " + std::to_string(entry) + " does not exist in " + std::string(templateTable);
            return result;
        }
        if (map > 5000)
        {
            result.error = "map id out of sane range (0-5000)";
            return result;
        }
        if (!IsFiniteFloat(x, 50000) || !IsFiniteFloat(y, 50000) || !IsFiniteFloat(z, 50000))
        {
            result.error = "position out of sane coordinate range (+/-50000)";
            return result;
        }
        if (!IsFiniteFloat(o, 10))
        {
            result.error = "orientation out of sane range (+/-10 radians)";
            return result;
        }

        std::ostringstream sql;
        sql << "INSERT INTO " << (isGo ? "gameobject" : "creature")
            << " (id, map, position_x, position_y, position_z, orientation) VALUES ("
            << entry << ", " << map << ", " << x << ", " << y << ", " << z << ", " << o << ");";
        result.humanReadableSql = sql.str();
        result.valid = true;
        return result;
    }
    else if (changeType == "add_quest_objective")
    {
        bool ok = true, tmpOk;
        uint32 type = getU32("type", tmpOk); ok &= tmpOk;
        uint32 index = getU32("index", tmpOk); ok &= tmpOk;
        uint32 objectId = getU32("object_id", tmpOk); ok &= tmpOk;
        uint32 amount = getU32("amount", tmpOk); ok &= tmpOk;
        bool descOk;
        std::string description = getStr("description", descOk);

        if (!ok)
        {
            result.error = "add_quest_objective requires integer type, index, object_id, amount";
            return result;
        }
        if (type > 20)
        {
            result.error = "objective type out of sane range (0-20)";
            return result;
        }
        if (amount == 0 || amount > 10000)
        {
            result.error = "amount out of sane range (1-10000)";
            return result;
        }
        if (description.size() > 255)
        {
            result.error = "description too long (max 255 characters)";
            return result;
        }

        std::ostringstream sql;
        sql << "INSERT INTO quest_template_objective (QuestID, Type, `Index`, ObjectID, Amount, Description) VALUES ("
            << questId << ", " << type << ", " << index << ", " << objectId << ", " << amount << ", '" << Escaped(description) << "');";
        result.humanReadableSql = sql.str();
        result.valid = true;
        return result;
    }
    else if (changeType == "set_creature_scriptname" || changeType == "set_gameobject_scriptname")
    {
        bool isGo = (changeType == "set_gameobject_scriptname");
        char const* templateTable = isGo ? "gameobject_template" : "creature_template";

        bool ok = true, tmpOk, nameOk;
        uint32 entry = getU32("entry", tmpOk); ok &= tmpOk;
        std::string scriptName = getStr("script_name", nameOk); ok &= nameOk;

        if (!ok)
        {
            result.error = "requires integer 'entry' and string 'script_name'";
            return result;
        }
        if (entry == 0 || !ExistsInTable(templateTable, "entry", entry))
        {
            result.error = "entry " + std::to_string(entry) + " does not exist in " + std::string(templateTable);
            return result;
        }
        if (!IsValidIdentifier(scriptName, 64))
        {
            result.error = "script_name must be 1-64 alphanumeric/underscore characters";
            return result;
        }

        std::ostringstream sql;
        sql << "UPDATE " << templateTable << " SET ScriptName = '" << scriptName << "' WHERE entry = " << entry << ";";
        result.humanReadableSql = sql.str();
        result.valid = true;
        return result;
    }
    else if (changeType == "link_creature_queststarter" || changeType == "link_creature_questender" ||
             changeType == "link_gameobject_queststarter" || changeType == "link_gameobject_questender")
    {
        bool isGo = (changeType.find("gameobject") != std::string::npos);
        bool isStarter = (changeType.find("queststarter") != std::string::npos);
        char const* linkTable = isGo ? (isStarter ? "gameobject_queststarter" : "gameobject_questender")
                                      : (isStarter ? "creature_queststarter" : "creature_questender");
        char const* templateTable = isGo ? "gameobject_template" : "creature_template";

        bool ok = true, tmpOk;
        uint32 entry = getU32("entry", tmpOk); ok &= tmpOk;

        if (!ok)
        {
            result.error = "requires integer 'entry'";
            return result;
        }
        if (entry == 0 || !ExistsInTable(templateTable, "entry", entry))
        {
            result.error = "entry " + std::to_string(entry) + " does not exist in " + std::string(templateTable);
            return result;
        }

        QueryResult dup = WorldDatabase.PQuery("SELECT COUNT(*) FROM %s WHERE id = %u AND quest = %u", linkTable, entry, questId);
        if (dup && dup->Fetch()[0].GetUInt32() > 0)
        {
            result.error = "This link already exists in " + std::string(linkTable) + " - refusing a duplicate insert";
            return result;
        }

        std::ostringstream sql;
        sql << "INSERT INTO " << linkTable << " (id, quest) VALUES (" << entry << ", " << questId << ");";
        result.humanReadableSql = sql.str();
        result.valid = true;
        return result;
    }

    result.error = "Unknown change_type: " + changeType;
    return result;
}

bool AiSqlChangeValidator::ApplyProposal(uint32 proposalId, uint32 approvingAccountId, std::string& outError)
{
    QueryResult proposal = WorldDatabase.PQuery(
        "SELECT status, change_type, quest_id, fields_json FROM ai_qa_proposals WHERE id = %u", proposalId);

    if (!proposal)
    {
        outError = "Proposal " + std::to_string(proposalId) + " not found";
        return false;
    }

    Field* pf = proposal->Fetch();
    std::string status = pf[0].GetString();
    std::string changeType = pf[1].GetString();
    uint32 questId = pf[2].GetUInt32();
    std::string fieldsJson = pf[3].GetString();

    if (status != "PENDING")
    {
        outError = "Proposal " + std::to_string(proposalId) + " is not PENDING (current status: " + status + ")";
        return false;
    }

    // Re-validate now, at approval time - the referenced quest/creature/
    // gameobject rows may have changed or been deleted since the proposal
    // was generated.
    ValidationResult validation = Validate(changeType, questId, fieldsJson);
    if (!validation.valid)
    {
        WorldDatabase.PExecute("UPDATE ai_qa_proposals SET status = 'FAILED' WHERE id = %u", proposalId);
        outError = "Re-validation failed at apply time: " + validation.error;
        return false;
    }

    json fields = json::parse(fieldsJson, nullptr, false);
    if (fields.is_discarded())
    {
        outError = "Internal error: stored fields_json is corrupt";
        return false;
    }

    SQLTransaction trans = WorldDatabase.BeginTransaction();
    std::string auditDetail = Escaped(validation.humanReadableSql);

    if (changeType == "add_creature_spawn" || changeType == "add_gameobject_spawn")
    {
        bool isGo = (changeType == "add_gameobject_spawn");
        uint32 entry = fields.value("entry", 0u);
        uint32 map = fields.value("map", 0u);
        float x = fields.value("position_x", 0.0f);
        float y = fields.value("position_y", 0.0f);
        float z = fields.value("position_z", 0.0f);
        float o = fields.value("orientation", 0.0f);

        if (isGo)
        {
            trans->PAppend("INSERT INTO gameobject (id, map, spawnMask, phaseMask, position_x, position_y, position_z, orientation, rotation2, rotation3, spawntimesecs, animprogress, state) "
                "VALUES (%u, %u, 1, 1, %f, %f, %f, %f, 0, 1, 120, 100, 1)", entry, map, x, y, z, o);
        }
        else
        {
            QueryResult maxGuid = WorldDatabase.PQuery("SELECT COALESCE(MAX(guid),0)+1 FROM creature");
            uint64 newGuid = maxGuid ? maxGuid->Fetch()[0].GetUInt64() : 1;
            trans->PAppend("INSERT INTO creature (guid, id, map, spawnMask, phaseMask, position_x, position_y, position_z, orientation, spawntimesecs, curhealth, curmana) "
                "VALUES (" UI64FMTD ", %u, %u, 1, 1, %f, %f, %f, %f, 120, 1, 0)", newGuid, entry, map, x, y, z, o);
        }
    }
    else if (changeType == "add_quest_objective")
    {
        uint32 type = fields.value("type", 0u);
        uint32 index = fields.value("index", 0u);
        uint32 objectId = fields.value("object_id", 0u);
        uint32 amount = fields.value("amount", 0u);
        std::string description = Escaped(fields.value("description", std::string()));

        trans->PAppend("INSERT INTO quest_template_objective (QuestID, Type, `Index`, ObjectID, Amount, Description) VALUES (%u, %u, %u, %u, %u, '%s')",
            questId, type, index, objectId, amount, description.c_str());
    }
    else if (changeType == "set_creature_scriptname" || changeType == "set_gameobject_scriptname")
    {
        bool isGo = (changeType == "set_gameobject_scriptname");
        uint32 entry = fields.value("entry", 0u);
        std::string scriptName = fields.value("script_name", std::string()); // already alnum/underscore-only, verified in Validate()

        trans->PAppend("UPDATE %s SET ScriptName = '%s' WHERE entry = %u",
            isGo ? "gameobject_template" : "creature_template", scriptName.c_str(), entry);
    }
    else if (changeType.rfind("link_", 0) == 0)
    {
        bool isGo = (changeType.find("gameobject") != std::string::npos);
        bool isStarter = (changeType.find("queststarter") != std::string::npos);
        char const* linkTable = isGo ? (isStarter ? "gameobject_queststarter" : "gameobject_questender")
                                      : (isStarter ? "creature_queststarter" : "creature_questender");
        uint32 entry = fields.value("entry", 0u);

        trans->PAppend("INSERT INTO %s (id, quest) VALUES (%u, %u)", linkTable, entry, questId);
    }
    else
    {
        outError = "Unknown change_type at apply time: " + changeType;
        return false;
    }

    trans->PAppend("INSERT INTO ai_qa_audit_log (actor_account, action, quest_id, detail) VALUES (%u, 'APPLY_PROPOSAL_%u', %u, '%s')",
        approvingAccountId, proposalId, questId, auditDetail.c_str());

    bool committed = WorldDatabase.DirectCommitTransaction(trans);

    if (committed)
    {
        WorldDatabase.PExecute("UPDATE ai_qa_proposals SET status = 'APPLIED', reviewed_by = %u, applied_at = NOW() WHERE id = %u",
            approvingAccountId, proposalId);
        return true;
    }
    else
    {
        WorldDatabase.PExecute("UPDATE ai_qa_proposals SET status = 'FAILED', reviewed_by = %u WHERE id = %u",
            approvingAccountId, proposalId);
        outError = "Database transaction failed while applying the change - see worldserver sql.sql log";
        return false;
    }
}
