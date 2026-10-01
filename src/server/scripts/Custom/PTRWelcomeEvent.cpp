////////////////////////////////////////////////////////////////////////////////
//
// PTR Welcome Event
//
// One-time scripted greeting: the FIRST time a character ever logs in while
// this feature is enabled, a temporary copy of the real "Archimonde" NPC
// (entry 85589 - a non-combat, friendly-faction stand-in, NOT the Hellfire
// Citadel raid boss) appears at a distance, walks up to the player,
// delivers a line in his own real voice, and despawns.
//
// Two other Archimonde entries were tried and rejected before this one:
// 91557's model (63803) has no row in creature_model_info at all, so the
// engine refuses to load/spawn it - confirmed via "Creature (Entry: 91557)
// has no model defined..." in DBErrors.log after live testing (the entity
// never spawned, sound never played). 110213's model (11686) DOES load,
// but 11686 is the WoW engine's well-known invisible/placeholder model -
// confirmed via live testing (the voice line played, DoAction fired, but
// nothing was ever visible). 85589 has a valid, non-invisible model
// (59660) and is otherwise unused - 0 existing spawns, empty ScriptName.
//
// The line is REAL Blizzard-recorded Archimonde voice-over (SoundKit 50661,
// "VO_62_HFR_Archimonde_Event_12"), not invented audio - WoW voice-over is
// pre-recorded and tied 1:1 to a specific SoundKit, so there is no way to
// make him say a made-up sentence out loud without recording new VO and
// shipping it as a client-side sound file (a client data change, out of
// scope here). What could NOT be verified: the official on-screen subtitle
// for this specific line - it isn't present in this database or in the
// reference database used for cross-checking, and Wowhead's sound pages
// don't expose transcripts to automated fetches. Rather than invent a
// quote and present it as Blizzard's real subtitle, the creature_text row
// for this line ships with NO caption text - only the real voice plays.
//
// This does NOT touch any other Archimonde entry in the database (not the
// real Hellfire Citadel raid boss, not any other cinematic copy) - it
// summons a temporary instance of entry 85589 alone, which has no existing
// spawns and no existing script, so nothing else is affected.
//
// WHY THE OLD "SUMMON IMMEDIATELY ON LOGIN" TIMING WAS WRONG, AND THE FIX:
// PTR Test Mode (PTRTestMode.cpp) teleports brand-new characters to the
// Dark Portal (map 1190) from PlayerScript::OnLogin. A cross-map
// Player::TeleportTo() does NOT relocate the player synchronously - it
// flags mSemaphoreTeleport_Far and finishes later, after the client
// acknowledges loading the new map. If this event summoned Archimonde
// immediately in its own OnLogin (using the player's position at that
// exact moment), it would do so BEFORE the teleport lands - Archimonde
// would appear in the character's original starting zone, not at the PTR
// coordinate. Fixed by never summoning from OnLogin directly: OnLogin only
// marks the character as "pending"; PlayerScript::OnUpdate then polls
// Player::IsBeingTeleported() every tick and only fires the greeting once
// it returns false, at which point GetPosition() is guaranteed to reflect
// wherever the character actually, finally is (the Dark Portal, once PTR
// Test Mode's teleport has landed - or their normal starting zone if PTR
// Test Mode is disabled and no teleport happens at all).
//
// Gated behind its own config, "PTR.WelcomeEvent.Enable", independent of
// PTR Test Mode's own switch - either can be turned on/off without touching
// the other.
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptPCH.h"
#include <mutex>
#include <unordered_set>

namespace
{
    const uint32 ARCHIMONDE_ENTRY = 85589;
    const float  APPROACH_DISTANCE = 15.0f;

    enum eWelcomeAction
    {
        ACTION_START_WELCOME = 0
    };

    bool HasSeenWelcome(uint32 p_GuidLow)
    {
        QueryResult l_Result = CharacterDatabase.PQuery(
            "SELECT 1 FROM character_welcome_event_done WHERE guid = %u", p_GuidLow);
        return l_Result != nullptr;
    }

    void MarkWelcomeSeen(uint32 p_GuidLow)
    {
        CharacterDatabase.PExecute(
            "INSERT INTO character_welcome_event_done (guid) VALUES (%u)", p_GuidLow);
    }

    // Characters that are eligible for the welcome but are still mid-login
    // (possibly still being teleported to the PTR start point). Guarded by
    // a mutex since different players can be updated from different map
    // update threads concurrently.
    std::mutex s_PendingMutex;
    std::unordered_set<uint32> s_PendingWelcomeGuids;
}

/// Entry 91557 - one of Blizzard's own non-combat, friendly-faction
/// "cinematic" Archimonde stand-ins (level 1, faction 35, no script, no
/// existing spawns) - safe to summon and walk around without any of the
/// real raid boss's combat kit.
class npc_ptr_welcome_archimonde : public CreatureScript
{
public:
    npc_ptr_welcome_archimonde() : CreatureScript("npc_ptr_welcome_archimonde") { }

    struct npc_ptr_welcome_archimondeAI : public ScriptedAI
    {
        npc_ptr_welcome_archimondeAI(Creature* creature) : ScriptedAI(creature)
        {
            m_PlayerGuid = 0;
        }

        uint64 m_PlayerGuid;

        void Reset() override
        {
            ClearDelayedOperations();
        }

        void IsSummonedBy(Unit* p_Summoner) override
        {
            m_PlayerGuid = p_Summoner->GetGUID();
        }

        void DoAction(int32 const p_Action) override
        {
            if (p_Action != eWelcomeAction::ACTION_START_WELCOME)
                return;

            uint64 l_PlayerGuid = m_PlayerGuid;

            TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] DoAction fired for summon guid=%u, player guid=%llu",
                me->GetGUIDLow(), (unsigned long long)l_PlayerGuid);

            // Entry 85589's creature_template carries UNIT_FLAG_DISABLE_MOVE,
            // UNIT_FLAG_TAXI_FLIGHT and UNIT_FLAG_UNK_29 (the Feign Death
            // flag) - it looks like Blizzard's own static/frozen-pose use of
            // this model. Strip them on just this temporary summon so it can
            // actually walk and doesn't render stuck in a "dead" pose; the
            // shared creature_template row (and any other use of entry
            // 85589) is untouched.
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE | UNIT_FLAG_RENAME | UNIT_FLAG_TAXI_FLIGHT | UNIT_FLAG_UNK_29 | UNIT_FLAG_SHEATHE);

            // Walk the full approach distance to the player
            AddTimedDelayedOperation(0, [this, l_PlayerGuid]() -> void
            {
                if (Player* l_Player = me->GetPlayer(*me, l_PlayerGuid))
                {
                    me->SetWalk(true);
                    me->GetMotionMaster()->MovePoint(0, l_Player->GetPositionX(), l_Player->GetPositionY(), l_Player->GetPositionZ());
                    TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] MovePoint issued toward (%.2f, %.2f, %.2f)",
                        l_Player->GetPositionX(), l_Player->GetPositionY(), l_Player->GetPositionZ());
                }
                else
                {
                    TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] MovePoint step: player guid %llu not found (offline?)", (unsigned long long)l_PlayerGuid);
                }
            });

            // ~15 yards at walking speed takes roughly 6s - deliver the
            // line (whispered, with its real voice-over sound, so only
            // this player hears/sees it) once he's arrived
            AddTimedDelayedOperation(6 * TimeConstants::IN_MILLISECONDS, [this, l_PlayerGuid]() -> void
            {
                me->AI()->Talk(1, l_PlayerGuid);
            });

            // Let the line play out, then leave
            AddTimedDelayedOperation(12 * TimeConstants::IN_MILLISECONDS, [this]() -> void
            {
                me->DespawnOrUnsummon();
            });
        }

        void UpdateAI(uint32 const p_Diff) override
        {
            UpdateOperations(p_Diff);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ptr_welcome_archimondeAI(creature);
    }
};

class playerScript_ptr_welcome_event : public PlayerScript
{
public:
    playerScript_ptr_welcome_event() : PlayerScript("playerScript_ptr_welcome_event") { }

    void OnLogin(Player* p_Player) override
    {
        if (!sWorld->getBoolConfig(CONFIG_PTR_WELCOME_EVENT_ENABLE))
            return;

        uint32 l_GuidLow = p_Player->GetGUIDLow();

        if (HasSeenWelcome(l_GuidLow))
            return;

        // Don't summon yet - PTR Test Mode's own OnLogin may still be about
        // to send this character across maps to the Dark Portal. Just mark
        // it pending; OnUpdate below fires the actual greeting once the
        // character is confirmed to have settled (see file header).
        std::lock_guard<std::mutex> l_Lock(s_PendingMutex);
        s_PendingWelcomeGuids.insert(l_GuidLow);
    }

    void OnLogout(Player* p_Player) override
    {
        std::lock_guard<std::mutex> l_Lock(s_PendingMutex);
        s_PendingWelcomeGuids.erase(p_Player->GetGUIDLow());
    }

    void OnUpdate(Player* p_Player, uint32 /*p_Diff*/) override
    {
        uint32 l_GuidLow = p_Player->GetGUIDLow();

        {
            std::lock_guard<std::mutex> l_Lock(s_PendingMutex);
            if (s_PendingWelcomeGuids.find(l_GuidLow) == s_PendingWelcomeGuids.end())
                return;

            // Still being teleported (e.g. PTR Test Mode's Dark Portal
            // transfer hasn't landed yet) - keep waiting.
            if (p_Player->IsBeingTeleported())
                return;

            s_PendingWelcomeGuids.erase(l_GuidLow);
        }

        // Config may have been toggled off while this character was
        // pending - respect that instead of greeting them anyway.
        if (!sWorld->getBoolConfig(CONFIG_PTR_WELCOME_EVENT_ENABLE))
            return;

        MarkWelcomeSeen(l_GuidLow);

        TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] Teleport settled for %s (guid %u): map=%u pos=(%.2f, %.2f, %.2f) o=%.2f - attempting summon of entry %u",
            p_Player->GetName(), l_GuidLow, p_Player->GetMapId(), p_Player->GetPositionX(), p_Player->GetPositionY(), p_Player->GetPositionZ(), p_Player->GetOrientation(), ARCHIMONDE_ENTRY);

        // GetClosePoint's angle is relative to the player's own current
        // facing (it adds GetOrientation() internally) - 0 means "straight
        // ahead", so Archimonde appears in view at the approach distance.
        float l_X, l_Y, l_Z;
        p_Player->GetClosePoint(l_X, l_Y, l_Z, p_Player->GetObjectSize(), APPROACH_DISTANCE, 0.0f);

        TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] Target point (%.2f, %.2f, %.2f) - height delta vs player: %.2f yards",
            l_X, l_Y, l_Z, l_Z - p_Player->GetPositionZ());

        Creature* l_Archimonde = p_Player->SummonCreature(ARCHIMONDE_ENTRY, l_X, l_Y, l_Z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 40000);
        if (!l_Archimonde)
        {
            TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] SummonCreature FAILED at (%.2f, %.2f, %.2f) - retrying close to player instead",
                l_X, l_Y, l_Z);

            p_Player->GetClosePoint(l_X, l_Y, l_Z, p_Player->GetObjectSize(), 5.0f, 0.0f);
            l_Archimonde = p_Player->SummonCreature(ARCHIMONDE_ENTRY, l_X, l_Y, l_Z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 40000);
        }

        if (l_Archimonde)
        {
            TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] Summon OK: creature guid=%u at (%.2f, %.2f, %.2f), calling DoAction",
                l_Archimonde->GetGUIDLow(), l_Archimonde->GetPositionX(), l_Archimonde->GetPositionY(), l_Archimonde->GetPositionZ());
            l_Archimonde->AI()->DoAction(eWelcomeAction::ACTION_START_WELCOME);
        }
        else
        {
            TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent DEBUG] SummonCreature FAILED even at close range - entry %u could not be summoned at all", ARCHIMONDE_ENTRY);
        }

        TC_LOG_ERROR("scripts.ptr", "[PTRWelcomeEvent] Welcomed %s (guid %u) with the Archimonde greeting.",
            p_Player->GetName(), l_GuidLow);
    }
};

void AddSC_ptr_welcome_event()
{
    new npc_ptr_welcome_archimonde();
    new playerScript_ptr_welcome_event();
}
