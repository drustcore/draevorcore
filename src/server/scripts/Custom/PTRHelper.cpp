////////////////////////////////////////////////////////////////////////////////
//
// PTR Helper
//
// A personal helper NPC for PTR testers, summoned on demand next to the
// player with the `.ptr` chat command, so nobody has to travel to it. It is
// only visible to the player who summoned it and despawns by itself.
//
// Menu: Garrison Resources, gold, Draenor flying, max professions, teleport
// to garrison, unstuck, reset instance locks.
//
// Everything is gated behind "PTR.Helper.Enable" and read straight from the
// config on use, so `.reload config` applies changes without a restart:
//   PTR.Helper.Enable            (0/1)
//   PTR.Helper.GarrisonResources (amount per claim)
//   PTR.Helper.Gold              (gold per claim)
//   PTR.Helper.RewardCooldown    (seconds between resource / gold claims)
//
// Claim cooldowns are kept in memory only (reset on restart) - fine for a
// PTR convenience feature.
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptPCH.h"
#include "Config.h"
#include "Chat.h"
#include "InstanceSaveMgr.h"
#include <cstdarg>

namespace PTRHelper
{
    enum
    {
        NpcPTRHelper            = 190001,

        SpellDraenorPathfinder  = 191645,
        SpellExpertRiding       = 34090,
        SpellArtisanRiding      = 34091,
        SpellMasterRiding       = 90265,
        SpellGarrisonHearthstone = 171253,

        MaxProfessionSkill      = 700,

        SummonDurationMs        = 3 * MINUTE * IN_MILLISECONDS,
        SummonCooldownSec       = 15
    };

    enum Actions
    {
        ActionResources = 1,
        ActionGold,
        ActionFlying,
        ActionProfessions,
        ActionGarrison,
        ActionUnstuck,
        ActionResetInstances,
        ActionClose
    };

    std::map<uint32, time_t> s_LastResourceClaim;
    std::map<uint32, time_t> s_LastGoldClaim;
    std::map<uint32, time_t> s_LastSummon;
    std::map<uint32, uint64> s_ActiveHelper;

    bool IsEnabled()
    {
        return sConfigMgr->GetBoolDefault("PTR.Helper.Enable", false);
    }

    /// Returns 0 when the claim is allowed, otherwise the seconds left.
    uint32 ClaimWait(std::map<uint32, time_t>& p_Claims, Player* p_Player)
    {
        uint32 l_Cooldown = uint32(sConfigMgr->GetIntDefault("PTR.Helper.RewardCooldown", 3600));
        auto l_Itr = p_Claims.find(p_Player->GetGUIDLow());
        if (l_Itr == p_Claims.end())
            return 0;

        time_t l_Ready = l_Itr->second + l_Cooldown;
        time_t l_Now = time(nullptr);
        return l_Ready > l_Now ? uint32(l_Ready - l_Now) : 0;
    }

    void Notify(Player* p_Player, char const* p_Format, ...)
    {
        char l_Buffer[256];
        va_list l_Args;
        va_start(l_Args, p_Format);
        vsnprintf(l_Buffer, sizeof(l_Buffer), p_Format, l_Args);
        va_end(l_Args);

        ChatHandler(p_Player).SendSysMessage(l_Buffer);
    }

    void NotifyWait(Player* p_Player, uint32 p_Seconds)
    {
        Notify(p_Player, "|cffc8a24a[PTR Helper]|r You can claim this again in %u min %u sec.", p_Seconds / 60, p_Seconds % 60);
    }

    void GiveResources(Player* p_Player)
    {
        if (uint32 l_Wait = ClaimWait(s_LastResourceClaim, p_Player))
            return NotifyWait(p_Player, l_Wait);

        int32 l_Amount = sConfigMgr->GetIntDefault("PTR.Helper.GarrisonResources", 5000);
        p_Player->ModifyCurrency(CURRENCY_TYPE_GARRISON_RESSOURCES, l_Amount, true, true, true);
        s_LastResourceClaim[p_Player->GetGUIDLow()] = time(nullptr);
        Notify(p_Player, "|cffc8a24a[PTR Helper]|r You received %d Garrison Resources.", l_Amount);
    }

    void GiveGold(Player* p_Player)
    {
        if (uint32 l_Wait = ClaimWait(s_LastGoldClaim, p_Player))
            return NotifyWait(p_Player, l_Wait);

        int32 l_Gold = sConfigMgr->GetIntDefault("PTR.Helper.Gold", 5000);
        p_Player->ModifyMoney(int64(l_Gold) * GOLD);
        s_LastGoldClaim[p_Player->GetGUIDLow()] = time(nullptr);
        Notify(p_Player, "|cffc8a24a[PTR Helper]|r You received %d gold.", l_Gold);
    }

    void GiveFlying(Player* p_Player)
    {
        if (!sSpellMgr->GetSpellInfo(SpellDraenorPathfinder))
            return Notify(p_Player, "|cffc8a24a[PTR Helper]|r Draenor flying is not available on this server.");

        // Draenor Pathfinder only unlocks flying there; the character still needs a flying riding skill.
        if (!p_Player->HasSpell(SpellExpertRiding) && !p_Player->HasSpell(SpellArtisanRiding) && !p_Player->HasSpell(SpellMasterRiding))
            p_Player->learnSpell(SpellArtisanRiding, false);

        if (!p_Player->HasSpell(SpellDraenorPathfinder))
            p_Player->learnSpell(SpellDraenorPathfinder, false);

        Notify(p_Player, "|cffc8a24a[PTR Helper]|r You can now fly in Draenor.");
    }

    void MaxProfessions(Player* p_Player)
    {
        uint32 l_Count = 0;

        for (uint32 l_I = 0; l_I < sSkillLineStore.GetNumRows(); ++l_I)
        {
            SkillLineEntry const* l_Skill = sSkillLineStore.LookupEntry(l_I);
            if (!l_Skill || (l_Skill->categoryId != SKILL_CATEGORY_PROFESSION && l_Skill->categoryId != SKILL_CATEGORY_SECONDARY))
                continue;

            if (!p_Player->HasSkill(l_Skill->id))
                continue;

            p_Player->SetSkill(l_Skill->id, p_Player->GetSkillStep(l_Skill->id), MaxProfessionSkill, MaxProfessionSkill);
            ++l_Count;
        }

        if (l_Count)
            Notify(p_Player, "|cffc8a24a[PTR Helper]|r %u profession(s) raised to %u.", l_Count, uint32(MaxProfessionSkill));
        else
            Notify(p_Player, "|cffc8a24a[PTR Helper]|r You don't know any professions yet. Learn one from a trainer first.");
    }

    void TeleportToGarrison(Player* p_Player)
    {
        if (p_Player->isInCombat())
            return Notify(p_Player, "|cffc8a24a[PTR Helper]|r You can't do that while in combat.");

        // The Garrison Hearthstone spell knows where each character's own garrison is and fails cleanly without one.
        p_Player->CastSpell(p_Player, SpellGarrisonHearthstone, true);
    }

    void Unstuck(Player* p_Player)
    {
        if (p_Player->isInCombat())
            return Notify(p_Player, "|cffc8a24a[PTR Helper]|r You can't do that while in combat.");

        if (p_Player->isDead())
            p_Player->ResurrectPlayer(1.0f);

        p_Player->TeleportTo(p_Player->m_homebindMapId, p_Player->m_homebindX, p_Player->m_homebindY, p_Player->m_homebindZ, p_Player->GetOrientation());
    }

    /// Same loop as `.instance unbind all` (cs_instance.cpp), minus the map the player is currently in.
    void ResetInstances(Player* p_Player)
    {
        uint32 l_Count = 0;

        for (uint8 l_I = 0; l_I < Difficulty::MaxDifficulties; ++l_I)
        {
            Player::BoundInstancesMap& l_Binds = p_Player->GetBoundInstances(Difficulty(l_I));
            for (Player::BoundInstancesMap::iterator l_Itr = l_Binds.begin(); l_Itr != l_Binds.end();)
            {
                if (l_Itr->first != p_Player->GetMapId())
                {
                    p_Player->UnbindInstance(l_Itr, Difficulty(l_I));
                    ++l_Count;
                }
                else
                    ++l_Itr;
            }
        }

        Notify(p_Player, "|cffc8a24a[PTR Helper]|r %u instance lock(s) reset.", l_Count);
    }

    bool Summon(Player* p_Player)
    {
        if (!IsEnabled())
        {
            Notify(p_Player, "|cffc8a24a[PTR Helper]|r The PTR Helper is currently disabled.");
            return false;
        }

        if (p_Player->isInCombat() || p_Player->InBattleground() || p_Player->InArena() || p_Player->GetMap()->IsDungeon())
        {
            Notify(p_Player, "|cffc8a24a[PTR Helper]|r You can't call the helper right now (combat, dungeon or battleground).");
            return false;
        }

        uint32 l_GuidLow = p_Player->GetGUIDLow();
        time_t l_Now = time(nullptr);
        auto l_Last = s_LastSummon.find(l_GuidLow);
        if (l_Last != s_LastSummon.end() && l_Last->second + SummonCooldownSec > l_Now)
        {
            Notify(p_Player, "|cffc8a24a[PTR Helper]|r Please wait a few seconds before calling the helper again.");
            return false;
        }

        // Only one helper per player: drop the previous one if it is still around.
        auto l_Active = s_ActiveHelper.find(l_GuidLow);
        if (l_Active != s_ActiveHelper.end())
        {
            if (Creature* l_Old = Unit::GetCreature(*p_Player, l_Active->second))
                l_Old->DespawnOrUnsummon();
        }

        float l_X, l_Y, l_Z;
        p_Player->GetClosePoint(l_X, l_Y, l_Z, p_Player->GetObjectSize(), 2.5f);
        Position l_Pos;
        l_Pos.Relocate(l_X, l_Y, l_Z, p_Player->GetAngle(l_X, l_Y) + float(M_PI));

        // viewerGuid: visible to the summoner only, so testers don't crowd each other with helpers.
        TempSummon* l_Helper = p_Player->SummonCreature(NpcPTRHelper, l_Pos, TEMPSUMMON_TIMED_DESPAWN, SummonDurationMs, 0, p_Player->GetGUID());
        if (!l_Helper)
        {
            Notify(p_Player, "|cffc8a24a[PTR Helper]|r The helper could not be summoned here.");
            return false;
        }

        s_LastSummon[l_GuidLow] = l_Now;
        s_ActiveHelper[l_GuidLow] = l_Helper->GetGUID();
        return true;
    }
}

/// 190001 - PTR Helper
class npc_ptr_helper : public CreatureScript
{
    public:
        npc_ptr_helper() : CreatureScript("npc_ptr_helper") { }

        bool OnGossipHello(Player* p_Player, Creature* p_Creature) override
        {
            using namespace PTRHelper;

            // Only the player who called this helper may use it.
            TempSummon* l_Summon = p_Creature->ToTempSummon();
            if (!IsEnabled() || !l_Summon || l_Summon->GetSummonerGUID() != p_Player->GetGUID())
                return true;

            p_Player->PlayerTalkClass->ClearMenus();

            int32 l_Resources = sConfigMgr->GetIntDefault("PTR.Helper.GarrisonResources", 5000);
            int32 l_Gold = sConfigMgr->GetIntDefault("PTR.Helper.Gold", 5000);

            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_MONEY_BAG, (std::string("Give me ") + std::to_string(l_Resources) + " Garrison Resources.").c_str(), GOSSIP_SENDER_MAIN, ActionResources);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_MONEY_BAG, (std::string("Give me ") + std::to_string(l_Gold) + " gold.").c_str(), GOSSIP_SENDER_MAIN, ActionGold);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_TAXI, "Let me fly in Draenor.", GOSSIP_SENDER_MAIN, ActionFlying);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_TRAINER, "Max out my professions.", GOSSIP_SENDER_MAIN, ActionProfessions);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_TAXI, "Take me to my garrison.", GOSSIP_SENDER_MAIN, ActionGarrison);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "I'm stuck - send me to my hearthstone location.", GOSSIP_SENDER_MAIN, ActionUnstuck);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_BATTLE, "Reset my instance locks.", GOSSIP_SENDER_MAIN, ActionResetInstances);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Nothing, thanks.", GOSSIP_SENDER_MAIN, ActionClose);
            p_Player->SEND_GOSSIP_MENU(1, p_Creature->GetGUID());
            return true;
        }

        bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 /*p_Sender*/, uint32 p_Action) override
        {
            using namespace PTRHelper;

            p_Player->PlayerTalkClass->ClearMenus();
            p_Player->PlayerTalkClass->SendCloseGossip();

            TempSummon* l_Summon = p_Creature->ToTempSummon();
            if (!IsEnabled() || !l_Summon || l_Summon->GetSummonerGUID() != p_Player->GetGUID())
                return true;

            switch (p_Action)
            {
                case ActionResources:      GiveResources(p_Player);      break;
                case ActionGold:           GiveGold(p_Player);           break;
                case ActionFlying:         GiveFlying(p_Player);         break;
                case ActionProfessions:    MaxProfessions(p_Player);     break;
                case ActionGarrison:       TeleportToGarrison(p_Player); break;
                case ActionUnstuck:        Unstuck(p_Player);            break;
                case ActionResetInstances: ResetInstances(p_Player);     break;
                default:                                                 break;
            }

            // Teleports take the player away; otherwise the helper stays for the rest of its 3 minutes.
            if (p_Action == ActionGarrison || p_Action == ActionUnstuck || p_Action == ActionClose)
                p_Creature->DespawnOrUnsummon(1000);

            return true;
        }
};

/// `.ptr` - summons the PTR Helper next to the player (available to every account while PTR.Helper.Enable is on).
class ptr_helper_commandscript : public CommandScript
{
    public:
        ptr_helper_commandscript() : CommandScript("ptr_helper_commandscript") { }

        ChatCommand* GetCommands() const override
        {
            static ChatCommand l_CommandTable[] =
            {
                { "ptr",    SEC_PLAYER,     false,  &HandlePTRCommand,  "", NULL },
                { NULL,     0,              false,  NULL,               "", NULL }
            };
            return l_CommandTable;
        }

        static bool HandlePTRCommand(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_Player = p_Handler->GetSession() ? p_Handler->GetSession()->GetPlayer() : nullptr;
            if (!l_Player)
                return false;

            PTRHelper::Summon(l_Player);
            return true;
        }
};

void AddSC_ptr_helper()
{
    new npc_ptr_helper();
    new ptr_helper_commandscript();
}
