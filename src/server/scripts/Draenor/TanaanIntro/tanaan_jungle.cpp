////////////////////////////////////////////////////////////////////////////////
//
//  MILLENIUM-STUDIO
//  Copyright 2016 Millenium-studio SARL
//  All Rights Reserved.
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptPCH.h"
#include "ScriptedEscortAI.h"
#include "tanaan_jungle.h"
#include "GameObjectAI.h"
#include "NPCHandler.h"
#include "Vehicle.h"
#include "PhaseMgr.h"
#include "Common.h"

Position g_ShatteredHandSpawn[4] =
{
    { 4419.8500f, -2783.7099f, 15.9326f, 4.84f }, ///< Pos 0, extreme right
    { 4408.6499f, -2786.5200f, 14.3980f, 4.82f }, ///< Pos 1, right
    { 4395.9501f, -2786.4499f, 14.4047f, 4.82f }, ///< Pos 2, left
    { 4384.6699f, -2781.9299f, 15.9378f, 4.58f }  ///< Pos 3, extreme left
};

bool CheckPosition(Unit* p_SourceUnit, float p_XEstimation, float p_YEstimation)
{
    Position l_Pos;
    p_SourceUnit->GetPosition(&l_Pos);

    return ((l_Pos.m_positionX <= p_XEstimation + 1.0f && l_Pos.m_positionX >= p_XEstimation - 1.0f) &&
            (l_Pos.m_positionY <= p_YEstimation + 1.0f && l_Pos.m_positionY >= p_YEstimation - 1.0f));
}

////////////////////////////////////////////////////////////////////////////////
//
// Tanaan Jungle Intro - per-player scenario isolation
//
// Real Blizzard WoD plays this questline as a fully personal scenario: two
// players at identical quest progress, standing on the same spot, never see
// each other. This fork's phase system (the legacy 16-bit `phaseMask` set up
// throughout UpdatePhaseMask below) cannot provide that on its own - it's a
// shared, quest-state-derived bitmask, so two players who happen to be at the
// same step always compute the same bits and stay mutually visible. This was
// checked against this fork's own history (the newer PhaseMgr/phase_definitions
// system just collapses back into that same phaseMask field) and against a
// separate Legion-era reference core, which turned out to have the identical
// limitation under a fancier (real set-based) phase model - even there,
// personal scenario content rides the same shared/bucketed condition-driven
// phasing, not per-player-unique isolation. Legion's actual "personal phase"
// wire format (SMSG_PHASE_SHIFT_CHANGE's PersonalGUID field) is retail-only
// client protocol that a WoD 6.2.3 client cannot parse, and even Legion's own
// server code never populates that field - so there is nothing genuinely
// portable to copy from it for this problem.
//
// What both cores DO already have, working and wired into the exact same
// core visibility gate (WorldObject::canSeeOrDetect, Object.cpp), is the
// "personal visibility list" (_visibilityPlayerList / MustBeVisibleOnlyFor-
// SomePlayers / AddPlayerInPersonnalVisibilityList): a per-object allow-list
// of player GUIDs, until now only ever used to hide a summoned creature or
// GameObject from everyone except a specific player. Nothing in either
// codebase ever put a real Player object into another object's list. Doing
// that is safe now: WorldObject::canSeeOrDetect was adjusted (see Object.cpp)
// so this allow-list only restricts Player-vs-Player checks - a non-player
// looker (creature AI aggro/LoS, hostile references, spell/aura targeting,
// totems, etc.) still sees/targets the "isolated" player exactly as before,
// so quest combat, healing, and mob aggro are unaffected. Only what one
// player's client renders of another player changes.
//
// SyncTanaanPersonalVisibility keeps a player's own _visibilityPlayerList in
// sync with whether they should currently be isolated: exactly one entry
// (their own GUID) while isolated, empty otherwise. It's idempotent - safe
// to call on every login/quest accept/quest reward/quest abandon/zone change
// without growing the list or re-triggering unnecessarily.
void SyncTanaanPersonalVisibility(Player* p_Player, bool p_ShouldBeIsolated)
{
    uint64 l_Guid = p_Player->GetGUID();
    bool l_CurrentlyIsolated = p_Player->IsPlayerInPersonnalVisibilityList(l_Guid);

    if (p_ShouldBeIsolated && !l_CurrentlyIsolated)
        p_Player->AddPlayerInPersonnalVisibilityList(l_Guid);
    else if (!p_ShouldBeIsolated && l_CurrentlyIsolated)
        p_Player->RemovePlayerFromPersonnalVisibilityList(l_Guid);
}

/*  Khadgar's Arcane Aegis  -> 165667 
	Flying capsules			-> 165666
	Vengeance of Earth (thrall) -> 165843 
	164677 - thaelin / 167689 - hansel

	164024 -> warsong banner

*/

/// Passive Scene Object
class playerScript_quests_custom_gestion : public PlayerScript
{
    public:
        playerScript_quests_custom_gestion() : PlayerScript("playerScript_quests_custom_gestion") { }

        void OnItemLooted(Player* p_Player, Item* p_Item)
        {
            if (p_Item && p_Item->GetVisibleEntry() == 112323)
                p_Player->AddAura(162676, p_Player);
        }

        void OnQuestComplete(Player* p_Player, Quest const* p_Quest)
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestShadowOfTheWorldbreaker)
                p_Player->RewardQuest(p_Quest, 0, nullptr);
        }
};

/// Passive Scene Object
class playerScript_cave_in : public PlayerScript
{
    public:
        playerScript_cave_in() : PlayerScript("playerScript_cave_in") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKillYourHundred)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKillYourHundred)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneCancel(Player* p_Player, uint32 p_SceneInstanceId) override
        {
            if (m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] == p_SceneInstanceId)
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhaseRocks | TanaanPhases::PhaseOlinLiadrin);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (p_Event == "EarlyPhase")
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseRocks | TanaanPhases::PhaseOlinLiadrin);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                }
            }
        }
};
playerScript_cave_in* g_CaveInScript = nullptr;

/// Kill Your Hundred: Khadgar's spot on the arena floor is uwow creature 258746 (4402.4, -2826.08, 5.12,
/// o 1.45, PhaseId 3314 = the arena phase, shared with the arena brawlers). The player is put 3 yd in
/// front of him, facing Kargath.
static Position const g_KillYourHundredArenaPos = { 4402.76f, -2823.10f, 5.50f, 1.45134f };

/// The arena entry scene (945) does not move the player, but Kill Your Hundred is accepted from Khadgar
/// at the end of the bridge path, ~175 yd from Kargath. When the scene then fired, Kargath's 80 yd
/// searches (the scene's "Phase" event, his brawler summon) found nobody and the arena stayed empty.
/// A player who is still outside is moved onto the arena floor before the scene starts.
/// Returns the position the scene should play at.
static Position TanaanEnterKargathArena(Player* p_Player)
{
    Position l_Pos;
    p_Player->GetPosition(&l_Pos);

    if (p_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) == QUEST_STATUS_INCOMPLETE
        && !p_Player->FindNearestCreature(TanaanCreatures::NpcKargath, 80.0f))
    {
        p_Player->NearTeleportTo(g_KillYourHundredArenaPos.m_positionX, g_KillYourHundredArenaPos.m_positionY,
            g_KillYourHundredArenaPos.m_positionZ, g_KillYourHundredArenaPos.m_orientation);
        l_Pos = g_KillYourHundredArenaPos;
    }

    return l_Pos;
}

/// Kargath only ever sends one brawler at a time, so 100 kills took hours. Everyone starts Kill Your
/// Hundred at 90 kills instead (and the paired "Add" counter at 89, which the brawler JustDied() logic
/// always keeps one behind), leaving the last 10 kills and the normal escape scene at 99/98.
static void TanaanKillYourHundredHeadStart(Player* p_Player)
{
    if (p_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) != QUEST_STATUS_INCOMPLETE)
        return;

    uint32 l_InArena = p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena);
    if (l_InArena < 90)
        p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditCombattantSlainInArena, 90 - l_InArena);

    uint32 l_Add = p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainAdd);
    if (l_Add < 89)
        p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditCombattantSlainAdd, 89 - l_Add);
}

/// Passive Scene Object
class playerScript_kill_your_hundred : public PlayerScript
{
    public:
        playerScript_kill_your_hundred() : PlayerScript("playerScript_kill_your_hundred") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;
        std::map<uint64, uint32> m_PlayerSceneSecondInstanceId;
        std::map<uint64, uint32> m_PlayerSceneThirdInstanceId;

        void OnLogin(Player* p_Player) override
        {
            if (p_Player->HasQuest(TanaanQuests::QuestKillYourHundred))
            {
                TanaanKillYourHundredHeadStart(p_Player);

                Position l_Pos = TanaanEnterKargathArena(p_Player);

                // Escape scene was started but never finished (only it grants the 100th kill): both
                // counters sit at 99 and no brawler is sent any more, so replay it straight away.
                if (p_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) == QUEST_STATUS_INCOMPLETE
                    && p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena) == 99
                    && p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainAdd) >= 99)
                {
                    m_PlayerSceneThirdInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneEscapingTheArena, 63, l_Pos);
                    return;
                }

                m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneEnterKarGathArena, 16, l_Pos);
            }
        }

        void OnQuestAccept(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestKillYourHundred)
            {
                uint32 l_PhaseMask = p_Player->GetPhaseMask();
                p_Player->SetPhaseMask(l_PhaseMask, true);

                TanaanKillYourHundredHeadStart(p_Player);

                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);

                Position l_Pos;
                p_Player->GetPosition(&l_Pos);
                p_Player->PlayScene(TanaanSceneObjects::SceneKargathYells, p_Player);
            }
        }

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKillYourHundred)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);

                if (m_PlayerSceneSecondInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneSecondInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneSecondInstanceId[p_Player->GetGUID()]);

                if (m_PlayerSceneThirdInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneThirdInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneThirdInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKillYourHundred)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);

                if (m_PlayerSceneSecondInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneSecondInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneSecondInstanceId[p_Player->GetGUID()]);

                if (m_PlayerSceneThirdInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneThirdInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneThirdInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneCancel(Player* p_Player, uint32 p_SceneInstanceId) override
        {
            if (m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] == p_SceneInstanceId)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (!p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjEnterTheArena))
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEnterTheArena, 1);

                // Must fire every time this scene step is reached, NOT only when ObjEnterTheArena
                // is still 0 - that counter persists in the DB across quest abandon/re-accept, so a
                // player retrying this quest (counter already 1 from an earlier attempt) would
                // otherwise never get Kargath's first DoAction(ActionSummonHandBrawler) call and the
                // arena would stay permanently empty (0/100, confirmed live).
                if (Creature* l_Kargath = p_Player->FindNearestCreature(TanaanCreatures::NpcKargath, 80.0f))
                {
                    if (l_Kargath->AI())
                        l_Kargath->AI()->DoAction(TanaanActions::ActionSummonHandBrawler);
                }

                uint32 l_ArenaBits = TanaanPhases::PhaseArenaOrcs;

                if (p_Player->GetTeamId() == TEAM_ALLIANCE)
                    l_ArenaBits |= TanaanPhases::PhaseArenaPrisonnersAlly;
                else if (p_Player->GetTeamId() == TEAM_HORDE)
                    l_ArenaBits |= TanaanPhases::PhaseArenaPrisonnersHorde;

                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (l_ArenaBits);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                m_PlayerSceneSecondInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneKargathFight, 16, l_Pos);
            }
            else if (m_PlayerSceneThirdInstanceId[p_Player->GetGUID()] == p_SceneInstanceId)
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhaseAfterArena);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (p_Event == "Phase")
                {
                    if (!p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjEnterTheArena))
                        p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEnterTheArena, 1);

                    // See matching comment in OnSceneCancel above - must fire unconditionally, not
                    // only when ObjEnterTheArena is still unsatisfied.
                    if (Creature* l_Kargath = p_Player->FindNearestCreature(TanaanCreatures::NpcKargath, 80.0f))
                    {
                        if (l_Kargath->AI())
                            l_Kargath->AI()->DoAction(TanaanActions::ActionSummonHandBrawler);
                    }

                    uint32 l_ArenaBits = TanaanPhases::PhaseArenaOrcs;

                    if (p_Player->GetTeamId() == TEAM_ALLIANCE)
                        l_ArenaBits |= TanaanPhases::PhaseArenaPrisonnersAlly;
                    else if (p_Player->GetTeamId() == TEAM_HORDE)
                        l_ArenaBits |= TanaanPhases::PhaseArenaPrisonnersHorde;

                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (l_ArenaBits);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                    m_PlayerSceneSecondInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneKargathFight, 16, l_Pos);
                }
                else if (p_Event == "Credit")
                    p_Player->CancelStandaloneScene(p_SceneInstanceID);
            }

            bool l_HasSecondScript = std::count_if(m_PlayerSceneSecondInstanceId.begin(), m_PlayerSceneSecondInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasSecondScript)
            {
                if (p_Event == "credit")
                    p_Player->CancelStandaloneScene(p_SceneInstanceID);
            }

            bool l_HasThirdScript = std::count_if(m_PlayerSceneThirdInstanceId.begin(), m_PlayerSceneThirdInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasThirdScript)
            {
                TC_LOG_ERROR("scripts.tanaan", "[KYH-ESCAPE] OnSceneTriggerEvent (third script) guid=%u sceneInstanceId=%u event='%s'",
                    p_Player->GetGUIDLow(), p_SceneInstanceID, p_Event.c_str());

                if (p_Event == "Hundred")
                {
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditCombattantSlainInArena, 1);

                    // Fallback: the scene's own client-side script is supposed to follow up with a
                    // separate "Credit" trigger event once the 100-kill sequence finishes, which is
                    // what normally grants CreditEscapeKargathArena and closes this scene. Confirmed
                    // live (DB objective dump) that "Hundred" reliably reaches the full count (100),
                    // but "Credit" was never received afterward - "Escape Kargath's arena" stayed at
                    // 0/1 indefinitely with the player otherwise done. Since this "Hundred" event is
                    // itself server-authoritative proof the kill count just completed, finalize the
                    // escape credit right here instead of depending solely on the separate client
                    // event. Harmless if "Credit" does eventually arrive too - QuestObjectiveSatisfy
                    // is idempotent once the objective is already complete, and cancelling an
                    // already-cancelled scene is a no-op.
                    if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena) >= 100)
                    {
                        TC_LOG_ERROR("scripts.tanaan", "[KYH-ESCAPE] InArena reached 100 via 'Hundred' event but 'Credit' fallback engaging - guid=%u sceneInstanceId=%u",
                            p_Player->GetGUIDLow(), p_SceneInstanceID);
                        p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEscapeKargathArena, 1);
                        p_Player->CancelStandaloneScene(p_SceneInstanceID);

                        // The actual physical arena exit (Doodad_6ih_ironhorde_gate001/002, type=0
                        // door) has no ScriptName at all and spawns GO_STATE_READY (closed) with no
                        // code anywhere to ever open it - a completely separate bug from the missing
                        // "Credit" event above. It's correctly phased (PhaseArenaOrcs, visible only
                        // during the fight) but was permanently solid regardless of kill progress.
                        // Open both gates exactly at the confirmed 100th-kill moment - never at quest
                        // accept, never unconditionally.
                        if (GameObject* l_Gate1 = GetClosestGameObjectWithEntry(p_Player, TanaanGameObjects::GobKargathArenaGate001, 200.0f))
                            l_Gate1->SetGoState(GO_STATE_ACTIVE);

                        if (GameObject* l_Gate2 = GetClosestGameObjectWithEntry(p_Player, TanaanGameObjects::GobKargathArenaGate002, 200.0f))
                            l_Gate2->SetGoState(GO_STATE_ACTIVE);

                        // ROOT CAUSE of NPCs disappearing / cave-progression NPCs never appearing after
                        // this quest: playerScript_enter_tanaan::UpdatePhaseMask()'s QUEST_STATUS_COMPLETE
                        // branch (which teleports the player near the turn-in Khadgar and grants
                        // PhaseCaveGroup | PhaseOlinLiadrin - the exact bits the next-stage cave NPCs
                        // need) only ever runs from OnLogin/OnQuestAccept/OnQuestReward/OnQuestAbandon.
                        // None of those fire when QuestObjectiveSatisfy() silently completes the quest's
                        // last objective right here - so the player was left in their old arena-era phase
                        // indefinitely, with no cave-stage NPCs ever appearing, until some unrelated event
                        // elsewhere in the zone happened to trigger a recompute. Replicate that same
                        // teleport + phase grant directly, right here, the instant the quest completes
                        // (playerScript_enter_tanaan is defined later in this file, so its instance can't
                        // be called from here without a forward-declared incomplete type - inlining the
                        // few lines it would have run is simpler and avoids that entirely).
                        {
                            uint32 l_CaveRevertPhaseMask = p_Player->GetPhaseMask();
                            l_CaveRevertPhaseMask |= TanaanPhases::PhaseCaveGroup;
                            l_CaveRevertPhaseMask |= TanaanPhases::PhaseOlinLiadrin;
                            p_Player->SetPhaseMask(l_CaveRevertPhaseMask, true);
                        }
                        p_Player->NearTeleportTo(4511.1216f, -2637.9119f, 2.4f, p_Player->GetOrientation());
                    }
                }
                else if (p_Event == "Update")
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseAfterArena);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                }
                else if (p_Event == "Credit")
                {
                    Position l_Pos;
                    p_Player->GetPosition(&l_Pos);
                    TC_LOG_ERROR("scripts.tanaan", "[KYH-ESCAPE] Credit event received - granting CreditEscapeKargathArena guid=%u", p_Player->GetGUIDLow());
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEscapeKargathArena, 1);
                    p_Player->CancelStandaloneScene(p_SceneInstanceID);

                    if (g_CaveInScript)
                        g_CaveInScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneCaveIn, 16, l_Pos);
                }
            }
        }
};
playerScript_kill_your_hundred* g_KillYourHundredPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_cavern_teleport : public PlayerScript
{
    public:
        playerScript_cavern_teleport() : PlayerScript("playerScript_cavern_teleport") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerHorde || (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerAlly))
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);

                // ROOT CAUSE of "rocks don't break, can't pass" after turning in Keli'dan the
                // Breaker: this handler previously only cancelled an already-tracked standalone
                // scene, relying on that cancellation's OnSceneCancel callback (below) to actually
                // grant PhaseCaveLastRock and teleport the player through. If no scene was ever
                // tracked for this player (m_PlayerSceneFirstInstanceId has no entry - confirmed
                // live), nothing happened at all on reward. Perform the same effect directly and
                // unconditionally here so reward always breaks through regardless of scene state.
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhaseCaveLastRock);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
                p_Player->TeleportTo(TanaanZones::MapTanaan, 4537.817f, -2291.243f, 32.451f, 0.728175f);
                p_Player->PlayScene(TanaanSceneObjects::SceneFromCaveToRidge, p_Player);
            }
        }

        void OnSceneCancel(Player* p_Player, uint32 p_sceneInstanceId) override
        {
            if (p_sceneInstanceId == m_PlayerSceneFirstInstanceId[p_Player->GetGUID()])
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhaseCaveLastRock);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
                p_Player->TeleportTo(TanaanZones::MapTanaan, 4537.817f, -2291.243f, 32.451f, 0.728175f);
                p_Player->PlayScene(TanaanSceneObjects::SceneFromCaveToRidge, p_Player);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if ((p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerHorde) || (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerAlly))
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (p_Event == "Teleport")
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseCaveLastRock);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    p_Player->TeleportTo(TanaanZones::MapTanaan, 4537.817f, -2291.243f, 32.451f, 0.728175f);
                    p_Player->PlayScene(TanaanSceneObjects::SceneFromCaveToRidge, p_Player);
                }
            }
        }
};
playerScript_cavern_teleport* g_CavernTeleportPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_map_shift : public PlayerScript
{
    public:
        playerScript_map_shift() : PlayerScript("playerScript_map_shift") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if ((p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerHorde) || (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerAlly))
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneCancel(Player* p_Player, uint32 p_sceneInstanceId) override
        {
            if (p_sceneInstanceId == m_PlayerSceneFirstInstanceId[p_Player->GetGUID()])
            {
                std::set<uint32> l_PhaseId, l_Terrainswap, l_InactiveTerrainSwap;
                l_Terrainswap.insert((uint32)TanaanZones::TerrainSwapID);
                l_InactiveTerrainSwap.insert((uint32)TanaanZones::TerrainSwapID);
                p_Player->GetSession()->SendSetPhaseShift(l_PhaseId, l_Terrainswap, l_InactiveTerrainSwap);

                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhasePoolMobs | TanaanPhases::PhaseGroupPool);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if ((p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerHorde) || (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerAlly))
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (p_Event == "Force Phase")
                {
                    std::set<uint32> l_PhaseId, l_Terrainswap, l_InactiveTerrainSwap;
                    l_Terrainswap.insert((uint32)TanaanZones::TerrainSwapID);
                    l_InactiveTerrainSwap.insert((uint32)TanaanZones::TerrainSwapID);
                    p_Player->GetSession()->SendSetPhaseShift(l_PhaseId, l_Terrainswap, l_InactiveTerrainSwap);
                }
            }
        }
};
playerScript_map_shift* g_MapShiftPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_gunpowder_plot : public PlayerScript
{
    public:
        playerScript_gunpowder_plot() : PlayerScript("playerScript_gunpowder_plot") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestTheGunpowderPlot)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestTheGunpowderPlot)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string /*p_Event*/) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                Creature* l_Speaker = p_Player->FindNearestCreature(TanaanCreatures::NpcHanselHeavyHands, 5.0f);

                if (!l_Speaker || !l_Speaker->AI())
                    return;

                /*if (p_Event == "TalkA")
                    /// TALK
                else if (p_Event == "TalkB")
                    /// TALK
                else if (p_Event == "TalkC")
                    /// TALK ///< p_Player->PlayScene(893, p_Player);
                else if (p_Event == "TalkD")
                    /// TALK*/
            }
        }
};
playerScript_gunpowder_plot* g_GunpowderPlotPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_taste_of_iron : public PlayerScript
{
    public:
        playerScript_taste_of_iron() : PlayerScript("playerScript_taste_of_iron") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestATasteOfIron)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                {
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
                    p_Player->RemoveAura(TanaanSpells::SpellTasteOfIronGameAura);
                }
            }
        }

        void OnSceneCancel(Player* p_Player, uint32 p_SceneInstanceId) override
        {
            if (p_SceneInstanceId == m_PlayerSceneFirstInstanceId[p_Player->GetGUID()])
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhaseCannonTurret);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                p_Player->CancelStandaloneScene(p_SceneInstanceId);
                p_Player->ExitVehicle();
                p_Player->RemoveAura(TanaanSpells::SpellTasteOfIronGameAura);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestATasteOfIron)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                {
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
                    p_Player->RemoveAura(TanaanSpells::SpellTasteOfIronGameAura);
                }
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                if (p_Event == "Credit")
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditIronHordeSlain, 1);
                else if (p_Event == "CancelGame")
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseCannonTurret);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                    p_Player->CancelStandaloneScene(p_SceneInstanceID);
                    p_Player->ExitVehicle();
                    p_Player->RemoveAura(TanaanSpells::SpellTasteOfIronGameAura);
                }
            }
        }
};
playerScript_taste_of_iron* g_TasteOfIronPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_the_home_stretch : public PlayerScript
{
    public:
        playerScript_the_home_stretch() : PlayerScript("playerScript_the_home_stretch") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && (p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchAlly || p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchHorde))
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && (p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchAlly || p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchHorde))
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                if (p_Event == "Damage")
                    p_Player->EnvironmentalDamage(DAMAGE_FIRE, urand(11230, 14320));
            }
        }
};
playerScript_the_home_stretch* g_TheHomeStretchPlayerScript = nullptr;

/// Passive Scene Object
class playerscript_bridge_destruction : public PlayerScript
{
    public:
        playerscript_bridge_destruction() : PlayerScript("playerscript_bridge_destruction") { }

        std::map<uint64, uint32> m_PlayerSceneFirstInstanceId;

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKargatharProvingGrounds)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestKargatharProvingGrounds)
            {
                if (m_PlayerSceneFirstInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneFirstInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneFirstInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasFirstScript = std::count_if(m_PlayerSceneFirstInstanceId.begin(), m_PlayerSceneFirstInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (l_HasFirstScript)
            {
                if (p_Event == "Bridge")
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseBridge);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                return;
            }
        }
};
playerscript_bridge_destruction* g_BridgeDestructionPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_blaze_of_glory : public PlayerScript
{
    public:
        playerScript_blaze_of_glory() : PlayerScript("playerScript_blaze_of_glory")
        {
            for (uint32 l_I = 0; l_I < sPathNodeStore.GetNumRows(); ++l_I)
            {
                PathNodeEntry const* l_NodeEntry = sPathNodeStore.LookupEntry(l_I);

                if (!l_NodeEntry || l_NodeEntry->PathID != BlazeOfGloryData::HutsPath)
                    continue;

                LocationEntry const* l_LocationEntry = sLocationStore.LookupEntry(l_NodeEntry->LocationID);

                if (!l_LocationEntry)
                    continue;

                Hut l_Hut
                {
                    l_LocationEntry->X,
                    l_LocationEntry->Y,
                    l_LocationEntry->Z,
                    false
                };

                m_HutsTemplate.push_back(l_Hut);
            }
        }

        void OnLogin(Player* p_Player) override
        {
            if (p_Player->HasQuest(TanaanQuests::QuestBlazeOfGlory))
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(BlazeOfGloryData::SceneId, 16, l_Pos);
                m_PlayerFiredHuts[p_Player->GetGUID()] = 0;
            }
        }

        void OnQuestAccept(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestBlazeOfGlory)
            {
                if (m_PlayerSceneInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneInstanceId.end())
                    p_Player->CancelStandaloneScene(m_PlayerSceneInstanceId[p_Player->GetGUID()]);

                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(BlazeOfGloryData::SceneId, 16, l_Pos);
                m_PlayerFiredHuts[p_Player->GetGUID()] = 0;
            }
        }

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestBlazeOfGlory &&
                m_PlayerSceneInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneInstanceId.end())
                p_Player->CancelStandaloneScene(m_PlayerSceneInstanceId[p_Player->GetGUID()]);
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasScript = std::count_if(m_PlayerSceneInstanceId.begin(), m_PlayerSceneInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (!l_HasScript)
                return;

            if (p_Event == "Visual" && p_Player->HasQuest(TanaanQuests::QuestBlazeOfGlory))
                p_Player->AddAura(BlazeOfGloryData::SpellTrailOfFlameVisual, p_Player);
            else if (p_Event == "Clear")
                p_Player->RemoveAura(BlazeOfGloryData::SpellTrailOfFlameVisual);
        }

        void OnCastInferno(Player* p_Player)
        {
            uint32 l_FiredCount = 0;

            for (uint32 l_I = 0; l_I < m_HutsTemplate.size(); l_I++)
            {
                if (!p_Player->IsInDist2d(m_HutsTemplate[l_I].X, m_HutsTemplate[l_I].Y, 20))
                    continue;

                uint32 l_HutFlag = 1 << l_I;

                if ((m_PlayerFiredHuts[p_Player->GetGUID()] & l_HutFlag) != 0)
                    continue;

                m_PlayerFiredHuts[p_Player->GetGUID()] |= l_HutFlag;
                l_FiredCount++;
            }

            if (const Quest* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestBlazeOfGlory))
            {
                if (const QuestObjective* l_Objective = l_Quest->GetQuestObjective(l_Quest->GetQuestObjectiveId(TanaanQuests::QuestBlazeOfGlory, 0)))
                    p_Player->ToPlayer()->QuestObjectiveSatisfy(l_Objective->ObjectID, l_FiredCount);
            }
        }

    private:
        std::map<uint64, uint32> m_PlayerSceneInstanceId;
        std::vector<Hut> m_HutsTemplate;
        std::map<uint64, uint32> m_PlayerFiredHuts;
};
playerScript_blaze_of_glory* g_BlazeOfGloryPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_a_potential_ally : public PlayerScript
{
    public:
        playerScript_a_potential_ally() : PlayerScript("playerScript_a_potential_ally") { }

        std::map<uint64, uint32> m_PlayerSceneInstanceId;

        void OnLogin(Player* p_Player) override
        {
            if (p_Player->HasQuest(TanaanQuests::QuestAPotentialAlly) || p_Player->HasQuest(TanaanQuests::QuestAPotentialAllyHorde))
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneRingOfFire, 16, l_Pos);
                TC_LOG_ERROR("scripts.tanaan", "[ POTENTIAL ALLY DEBUG ] OnLogin started RingOfFire scene for guid=%u, instanceId=%u", p_Player->GetGUIDLow(), m_PlayerSceneInstanceId[p_Player->GetGUID()]);
            }
        }

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
            if (p_Player && p_Quest && p_Quest->GetQuestId() == TanaanQuests::QuestAPotentialAlly &&
                m_PlayerSceneInstanceId.find(p_Player->GetGUID()) != m_PlayerSceneInstanceId.end())
                p_Player->CancelStandaloneScene(m_PlayerSceneInstanceId[p_Player->GetGUID()]);
        }

        void OnQuestAbandon(Player* p_Player, const Quest* p_Quest) override
        {
            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestAPotentialAlly:
                case TanaanQuests::QuestAPotentialAllyHorde:
                {
                    auto l_Itr = m_PlayerSceneInstanceId.find(p_Player->GetGUID());
                    if (l_Itr != m_PlayerSceneInstanceId.end())
                    {
                        p_Player->CancelStandaloneScene(l_Itr->second);
                        m_PlayerSceneInstanceId.erase(l_Itr);
                    }
                    break;
                }
                default:
                    break;
            }
        }

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            TC_LOG_ERROR("scripts.tanaan", "[ POTENTIAL ALLY DEBUG ] OnSceneTriggerEvent fired for guid=%u, sceneInstanceId=%u, event='%s'", p_Player->GetGUIDLow(), p_SceneInstanceID, p_Event.c_str());

            bool l_HasScript = std::count_if(m_PlayerSceneInstanceId.begin(), m_PlayerSceneInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            TC_LOG_ERROR("scripts.tanaan", "[ POTENTIAL ALLY DEBUG ] l_HasScript=%s (tracked instanceId for this guid=%u)", l_HasScript ? "YES" : "NO", m_PlayerSceneInstanceId.count(p_Player->GetGUID()) ? m_PlayerSceneInstanceId[p_Player->GetGUID()] : 0);

            if (!l_HasScript)
                return;

            if (p_Event == "Fire Gone" || p_Event == "Credit")
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhaseExarchMalaadar);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                switch (p_Player->GetTeamId())
                {
                    case TEAM_ALLIANCE:
                    {
                        if (!p_Player->GetQuestObjectiveCounter(272833))
                            p_Player->QuestObjectiveSatisfy(79537, 1);
                        break;
                    }
                    case TEAM_HORDE:
                    {
                        TC_LOG_ERROR("scripts.tanaan", "[ POTENTIAL ALLY DEBUG ] Horde credit path: obj272869=%u", p_Player->GetQuestObjectiveCounter(272869));
                        if (!p_Player->GetQuestObjectiveCounter(272869))
                            p_Player->QuestObjectiveSatisfy(78996, 1);
                        break;
                    }
                    default:
                        break;
                }
            }
        }
};
playerScript_a_potential_ally* g_APotentialAllyPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_scene_alliance_boat : public PlayerScript
{
    public:
        playerScript_scene_alliance_boat() : PlayerScript("playerScript_scene_alliance_boat") { }

        std::map<uint64, uint32> m_PlayerSceneInstanceId;

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasScript = std::count_if(m_PlayerSceneInstanceId.begin(), m_PlayerSceneInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (!l_HasScript)
                return;

            if (p_Event == "Teleport")
                p_Player->TeleportTo(TanaanZones::MapDraenor, 2308.9621f, 454.9409f, 6.0f, p_Player->GetOrientation());
        }
};
playerScript_scene_alliance_boat* g_SceneAllianceBoatPlayerScript = nullptr;

/// Passive Scene Object
class playerScript_scene_horde_boat : public PlayerScript
{
    public:
        playerScript_scene_horde_boat() : PlayerScript("playerScript_scene_horde_boat") { }

        std::map<uint64, uint32> m_PlayerSceneInstanceId;

        void OnSceneTriggerEvent(Player* p_Player, uint32 p_SceneInstanceID, std::string p_Event) override
        {
            bool l_HasScript = std::count_if(m_PlayerSceneInstanceId.begin(), m_PlayerSceneInstanceId.end(), [p_SceneInstanceID](const std::pair<uint64, uint32> &p_Pair) -> bool
            {
                return p_Pair.second == p_SceneInstanceID;
            });

            if (!l_HasScript)
                return;

            if (p_Event == "Teleport")
                p_Player->TeleportTo(TanaanZones::MapDraenor, 5538.213379f, 5015.2690f, 13.0f, p_Player->GetOrientation());
        }
};
playerScript_scene_horde_boat* g_SceneHordeBoatPlayerScript = nullptr;

/// Tanaan entering
class playerScript_enter_tanaan : public PlayerScript
{
    public:
        playerScript_enter_tanaan() : PlayerScript("playerScript_enter_tanaan") { }

		void UpdatePhaseMask(Player* p_Player)
		{
			if (p_Player->GetZoneId() == 7025) // Tanaan Intro
			{
				/// UPDATE PHASEMASK DEPENDING OF QUESTS
				uint32 l_PhaseMask = p_Player->GetPhaseMask();
				uint32 l_OldPhaseMask = l_PhaseMask;

				if (p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor) == QUEST_STATUS_COMPLETE)
				{
					l_PhaseMask = 31; // To avoid weird bugs we ensure the phases are correct at the starting of the questline
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_INCOMPLETE)
				{
					if (!p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjNorthernSpireDisabled))
					{
						p_Player->PlayScene(TanaanSceneObjects::SceneLightingSpireNorth, p_Player);

						l_PhaseMask |= TanaanPhases::PhaseChoGall;
					}

					if (!p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjSouthernSpireDisabled))
					{
						p_Player->PlayScene(TanaanSceneObjects::SceneLightingSpireSouth, p_Player);

						l_PhaseMask |= TanaanPhases::PhaseTeronGor;
					}
				}

				// Fallback: ChoGall/TeronGor are normally cleared by clicking the Mark of
				// Shadowmoon/Bleeding Hollow GameObjects (gob_mark_of_tanaan) while this quest
				// is still incomplete. If that click is ever missed, this ensures the bits don't
				// stay stuck once the quest is actually done.
				if (p_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_REWARDED || p_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_COMPLETE)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseChoGall;
					l_PhaseMask &= ~TanaanPhases::PhaseTeronGor;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestThePortalPower) == QUEST_STATUS_INCOMPLETE)
				{
					l_PhaseMask |= TanaanPhases::PhaseGulDan;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestCostOfWar) == QUEST_STATUS_COMPLETE)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseEscortGroup;
					l_PhaseMask |= TanaanPhases::PhaseGroupHouse;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestCostOfWar) == QUEST_STATUS_NONE || p_Player->GetQuestStatus(TanaanQuests::QuestCostOfWar) == QUEST_STATUS_FAILED)
				{
					l_PhaseMask |= TanaanPhases::PhasePortal;
					l_PhaseMask |= TanaanPhases::PhaseBridge;
					l_PhaseMask |= TanaanPhases::PhaseEscortGroup;
				}
				else
				{
					l_PhaseMask &= ~TanaanPhases::PhaseEscortGroup;
					// Previously PhasePortal stayed stuck on here (only ever cleared once the
					// much later QuestThePortalPower reaches REWARDED, below) - meaning the
					// portal never became passable right when Cost of War was accepted, as
					// intended. PhaseBridge is deliberately left alone - it's governed by the
					// separate, later bridge-destruction narrative (Kargathar Proving Grounds).
					l_PhaseMask &= ~TanaanPhases::PhasePortal;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestThePortalPower) == QUEST_STATUS_REWARDED || p_Player->GetQuestStatus(TanaanQuests::QuestThePortalPower) == QUEST_STATUS_COMPLETE)
				{
					l_PhaseMask &= ~TanaanPhases::PhasePortal;
					// Fallback: normally cleared by gob_static_rune while the quest is still
					// incomplete; ensures GulDan doesn't stay stuck if that click was missed.
					l_PhaseMask &= ~TanaanPhases::PhaseGulDan;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestBledDryAlly) == QUEST_STATUS_INCOMPLETE)
				{
					l_PhaseMask |= TanaanPhases::PhaseEasternCageAlly;
					l_PhaseMask |= TanaanPhases::PhaseSouthernCageAlly;
				}
				else if (p_Player->GetQuestStatus(TanaanQuests::QuestBledDryHorde) == QUEST_STATUS_INCOMPLETE)
				{
					l_PhaseMask |= TanaanPhases::PhaseEasternCageHorde;
					l_PhaseMask |= TanaanPhases::PhaseSouthernCageHorde;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestCostOfWar) != QUEST_STATUS_NONE && p_Player->GetQuestStatus(TanaanQuests::QuestCostOfWar) != QUEST_STATUS_FAILED)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseGroupHouse;
					l_PhaseMask |= TanaanPhases::PhaseAriokAltar;
					l_PhaseMask |= TanaanPhases::PhaseAltarGroup;
				}

				/// ALTAR ALTERCATION QUEST
				if (!p_Player->GetQuestObjectiveCounter(273075))
				{
					l_PhaseMask |= TanaanPhases::PhaseAriokAltar;
				}
				else if (p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_COMPLETE || (p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_REWARDED))
				{
					l_PhaseMask &= ~TanaanPhases::PhaseAriokAltar;
					l_PhaseMask &= ~TanaanPhases::PhaseAltarGroup;

					l_PhaseMask |= TanaanPhases::PhaseKhadgarBridge;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestKargatharProvingGrounds) == QUEST_STATUS_REWARDED)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseKhadgarBridge;
					l_PhaseMask |= TanaanPhases::PhaseGroupKillYourHundred;
					l_PhaseMask &= ~TanaanPhases::PhaseBridge;

					// Permanent, one-way marker (never cleared elsewhere) for "the bridge has been
					// destroyed" - PhaseGroupKillYourHundred alone is NOT reliable for gating the
					// destroyed bridge GO, because it gets cleared again a few lines below whenever
					// QuestKillYourHundred == INCOMPLETE (the actual arena fight). That left a real
					// window - Kargathar Proving Grounds turned in, but Kill Your Hundred not yet
					// finished - where PhaseBridge was already off and nothing else was reliably on,
					// making both the intact and destroyed bridge invisible at once.
					l_PhaseMask |= TanaanPhases::PhaseBridgeDestroyed;
				}
				else
				{
					// PhaseBridge (intact bridge) was previously ONLY ever granted inside the narrow
					// "CostOfWar == NONE/FAILED" window above - a one-shot grant, never re-derived
					// afterward. Any character whose phase happened to be computed for the first time
					// after that window already passed (e.g. quest state set up out of natural order)
					// permanently never received PhaseBridge, leaving the bridge invisible in BOTH
					// states (no PhaseBridge, and PhaseBridgeDestroyed not yet earned either) until
					// Kargathar Proving Grounds is eventually rewarded. Deriving it persistently here -
					// present whenever Kargathar Proving Grounds is not yet rewarded, same as
					// PhaseBridgeDestroyed's persistent derivation above - closes that gap completely.
					l_PhaseMask |= TanaanPhases::PhaseBridge;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestAPotentialAlly) == QUEST_STATUS_COMPLETE || p_Player->GetQuestStatus(TanaanQuests::QuestAPotentialAlly) == QUEST_STATUS_REWARDED)
					l_PhaseMask |= TanaanPhases::PhaseExarchMalaadar;

				if (p_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) == QUEST_STATUS_INCOMPLETE)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseExarchMalaadar;
					l_PhaseMask &= ~TanaanPhases::PhaseGroupKillYourHundred;
				}
				else if (p_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) == QUEST_STATUS_COMPLETE)
				{
					p_Player->NearTeleportTo(4511.1216f, -2637.9119f, 2.4f, p_Player->GetOrientation());
					l_PhaseMask |= TanaanPhases::PhaseCaveGroup;
					l_PhaseMask |= TanaanPhases::PhaseOlinLiadrin;
				}
				else if (p_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) == QUEST_STATUS_REWARDED)
				{
					l_PhaseMask |= TanaanPhases::PhaseCaveGroup;
					l_PhaseMask |= TanaanPhases::PhaseYrelQuestGiver;
					l_PhaseMask &= ~TanaanPhases::PhaseOlinLiadrin;
				}

				// Also after the turn-in: the Kill Your Hundred REWARDED branch above re-adds PhaseYrelQuestGiver on
				// every recompute, so checking only COMPLETE brought the quest-giver Yrel (79794) back next to the
				// turn-in Yrel once the quest was rewarded.
				if (p_Player->GetQuestStatus(TanaanQuests::QuestYrelTanaan) == QUEST_STATUS_COMPLETE || p_Player->GetQuestStatus(TanaanQuests::QuestYrelHorde) == QUEST_STATUS_COMPLETE
					|| p_Player->GetQuestStatus(TanaanQuests::QuestYrelTanaan) == QUEST_STATUS_REWARDED || p_Player->GetQuestStatus(TanaanQuests::QuestYrelHorde) == QUEST_STATUS_REWARDED)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseYrelQuestGiver;
					l_PhaseMask |= TanaanPhases::PhaseYrelQuestTaker;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestKeliDanTheBreakerAlly) == QUEST_STATUS_COMPLETE ||
					p_Player->GetQuestStatus(TanaanQuests::QuestKeliDanTheBreakerAlly) == QUEST_STATUS_REWARDED ||
					p_Player->GetQuestStatus(TanaanQuests::QuestKeliDanTheBreakerHorde) == QUEST_STATUS_COMPLETE ||
					p_Player->GetQuestStatus(TanaanQuests::QuestKeliDanTheBreakerHorde) == QUEST_STATUS_REWARDED)
				{
					l_PhaseMask |= TanaanPhases::PhaseCaveLastRock;
					l_PhaseMask |= TanaanPhases::PhasePoolMobs;
					l_PhaseMask |= TanaanPhases::PhaseGroupPool;
					l_PhaseMask |= TanaanPhases::PhaseLiadrinCordana;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_REWARDED)
				{
					l_PhaseMask &= ~TanaanPhases::PhasePoolMobs;
					l_PhaseMask &= ~TanaanPhases::PhaseGroupPool;
					l_PhaseMask &= ~TanaanPhases::PhaseLiadrinCordana;

					std::set<uint32> l_PhaseId, l_Terrainswap, l_InactiveTerrainSwap;
					l_Terrainswap.insert((uint32)TanaanZones::TerrainSwapID);
					l_InactiveTerrainSwap.insert((uint32)TanaanZones::TerrainSwapID);

					p_Player->GetSession()->SendSetPhaseShift(l_PhaseId, l_Terrainswap, l_InactiveTerrainSwap);
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestGaNarOfTheFrostwolf) != QUEST_STATUS_NONE)
				{
					l_PhaseMask |= TanaanPhases::PhaseThaelinQuestGiver;
					l_PhaseMask |= TanaanPhases::PhaseCannonTurret;
				}

				// Fallback: normally cleared by gob_worldbreaker_side_turret::OnGossipHello while
				// this quest is still incomplete; ensures it doesn't stay stuck if that click was
				// missed. Must run after the QuestGaNarOfTheFrostwolf block above, since that
				// block re-adds this bit unconditionally while its own quest is simply != NONE.
				if (p_Player->GetQuestStatus(TanaanQuests::QuestATasteOfIron) == QUEST_STATUS_REWARDED || p_Player->GetQuestStatus(TanaanQuests::QuestATasteOfIron) == QUEST_STATUS_COMPLETE)
					l_PhaseMask &= ~TanaanPhases::PhaseCannonTurret;

				if (p_Player->GetQuestStatus(TanaanQuests::QuestTakingATripToTheTopOfTheTank) != QUEST_STATUS_NONE)
				{
					l_PhaseMask &= ~TanaanPhases::PhaseThaelinQuestGiver;
					l_PhaseMask |= TanaanPhases::PhaseThaelinTurret;
					l_PhaseMask |= TanaanPhases::PhasePortalDestroyed;
				}

				if (p_Player->GetQuestStatus(TanaanQuests::QuestTheHomeStretchAlly) == QUEST_STATUS_COMPLETE || p_Player->GetQuestStatus(TanaanQuests::QuestTheHomeStretchHorde) == QUEST_STATUS_COMPLETE)
					l_PhaseMask |= TanaanPhases::PhaseFinalePhase;

				TC_LOG_ERROR("scripts.tanaan", "[ TANAAN PHASE DEBUG ] Player %s (GUID %u) Map %u Zone %u : OldPhaseMask=%u (0x%X) NewPhaseMask=%u (0x%X) Quest34398=%u Quest35933=%u",
					p_Player->GetName(), p_Player->GetGUIDLow(), p_Player->GetMapId(), p_Player->GetZoneId(),
					l_OldPhaseMask, l_OldPhaseMask, l_PhaseMask, l_PhaseMask,
					p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor), p_Player->GetQuestStatus(TanaanQuests::QuestAzerothLastStand));

				p_Player->SetPhaseMask(l_PhaseMask, true);

				// Personal scenario isolation (see SyncTanaanPersonalVisibility above):
				// active from the moment the intro chain is actually started until its
				// last known step (QuestShadowOfTheWorldbreaker) is turned in. A player
				// who never started this chain (status NONE - e.g. an alt just passing
				// through the zone, or a max-level character doing normal post-intro
				// Tanaan hub content, which by definition has this quest long since
				// REWARDED) is never isolated.
				bool l_ChainStarted  = p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor) != QUEST_STATUS_NONE;
				bool l_ChainFinished = p_Player->GetQuestStatus(TanaanQuests::QuestShadowOfTheWorldbreaker) == QUEST_STATUS_REWARDED;
				SyncTanaanPersonalVisibility(p_Player, l_ChainStarted && !l_ChainFinished);
			}
		}

        void OnUpdateZone(Player* p_Player, uint32 p_NewZoneId, uint32 p_OldZoneID, uint32 p_NewAreaId) override
        {
			// Safety net for the personal-visibility isolation set up in
			// UpdatePhaseMask: that function only runs while still inside zone
			// 7025, so leaving the zone by any means (hearth, GM teleport, taxi,
			// death recall, etc.) needs its own unconditional clear here -
			// otherwise a player who leaves mid-chain would stay invisible to
			// everyone else for the rest of the session with nothing left to
			// ever clear it.
			if (p_OldZoneID == TanaanZones::ZoneTanaanJungle && p_NewZoneId != TanaanZones::ZoneTanaanJungle)
				SyncTanaanPersonalVisibility(p_Player, false);

			if (p_NewZoneId != TanaanZones::ZoneTanaanJungle)
				return;

			/// To Tanaan from another Zone
			if (p_OldZoneID != TanaanZones::ZoneTanaanJungle)
			{
				uint32 l_PhaseMask = p_Player->GetPhaseMask();
				uint32 l_OldPhaseMask = l_PhaseMask;

				l_PhaseMask |= TanaanPhases::PhasePortal;
				l_PhaseMask |= TanaanPhases::PhaseChoGall;
				l_PhaseMask |= TanaanPhases::PhaseTeronGor;
				l_PhaseMask |= TanaanPhases::PhaseGulDan;

				TC_LOG_ERROR("scripts.tanaan", "[ TANAAN PHASE DEBUG ] OnUpdateZone entry: Player %s (GUID %u) OldZone=%u NewZone=%u : OldPhaseMask=%u (0x%X) NewPhaseMask=%u (0x%X)",
					p_Player->GetName(), p_Player->GetGUIDLow(), p_OldZoneID, p_NewZoneId, l_OldPhaseMask, l_OldPhaseMask, l_PhaseMask, l_PhaseMask);

				p_Player->SetPhaseMask(l_PhaseMask, true);

				p_Player->PlayScene(TanaanSceneObjects::SceneLoomingArmy, p_Player);
			}
        }

		void OnUpdateArea(Player* p_Player, uint32 p_NewAreaId, uint32 /*oldAreaID*/)
		{
			switch (p_NewAreaId)
			{
				case TanaanZones::AreaTheDarkPortal:
				{
					p_Player->PlayScene(TanaanSceneObjects::SceneLoomingArmy, p_Player);
					p_Player->PlayScene(TanaanSceneObjects::SceneSoulTrain, p_Player);
					break;
				}
				case TanaanZones::AreaHearthBlood:
				{
					p_Player->PlayScene(TanaanSceneObjects::SceneCuriousHatchets, p_Player);
					break;
				}
				case TanaanZones::AreaBleedingAltar:
				{
					p_Player->PlayScene(TanaanSceneObjects::SceneEyeOfKilrogg, p_Player);
					p_Player->PlayScene(TanaanSceneObjects::SceneBloodBowl, p_Player);
					break;
				}
				case TanaanZones::AreaUmbralHalls:
				{
					p_Player->PlayScene(TanaanSceneObjects::SceneUmbralHallsPortals, p_Player);
					p_Player->PlayScene(TanaanSceneObjects::SceneKelidanVisual1, p_Player);
					p_Player->PlayScene(TanaanSceneObjects::SceneKelidanVisual2, p_Player);
					break;
				}

				case TanaanZones::AreaBlackRockQuarry:
				{
					if (p_Player->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_INCOMPLETE)
					{
						p_Player->PlayScene(TanaanSceneObjects::SceneKhadgarAtDam, p_Player);

						switch (p_Player->GetTeamId())
						{
						case TEAM_ALLIANCE:
						{
							if (p_Player->GetQuestStatus(TanaanQuests::QuestKeliDanTheBreakerAlly) == QUEST_STATUS_COMPLETE)
							{
								if (Creature* l_Creature = GetClosestCreatureWithEntry(p_Player, TanaanCreatures::NpcBlackRockTrigger, 100.0f))
								{
									if (l_Creature->GetAI())
										l_Creature->AI()->SetGUID(p_Player->GetGUID());
								}
							}
							break;
						}
						case TEAM_HORDE:
						{
							if (p_Player->GetQuestStatus(TanaanQuests::QuestKeliDanTheBreakerHorde) == QUEST_STATUS_COMPLETE)
							{
								if (Creature* l_Creature = GetClosestCreatureWithEntry(p_Player, TanaanCreatures::NpcBlackRockTrigger, 100.0f))
								{
									if (l_Creature->GetAI())
										l_Creature->AI()->SetGUID(p_Player->GetGUID());
								}
							}
							break;
						}
						/// This can be happens
						case TEAM_NEUTRAL:
							break;
						}
					}
					break;
				default:
					break;
				}
			}
		}

        void OnLogin(Player* p_Player) override
        {
            if (p_Player->GetZoneId() == TanaanZones::ZoneTanaanJungle)
                UpdatePhaseMask(p_Player);
        }

        void OnQuestAbandon(Player* p_Player, const Quest* /*p_Quest*/) override
        {
            if (p_Player->GetZoneId() == TanaanZones::ZoneTanaanJungle)
                UpdatePhaseMask(p_Player);
        }

        void OnQuestAccept(Player* p_Player, const Quest* /*p_Quest*/) override
        {
            if (p_Player->GetZoneId() == TanaanZones::ZoneTanaanJungle)
                UpdatePhaseMask(p_Player);
        }

        void OnQuestReward(Player* p_Player, const Quest* p_Quest) override
        {
			switch (p_Quest->GetQuestId())
			{
				case TanaanQuests::QuestAzerothLastStand:
				{
					if (const Quest* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestOnslaughtEnd))
					{
						{
						    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
						    l_RevertPhaseMask |= (TanaanPhases::PhaseTeronGor | TanaanPhases::PhaseChoGall);
						    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
						}
						p_Player->AddQuest(l_Quest, nullptr);
					}
					break;
				}
			default:
				break;
			}

            // Every Tanaan quest turn-in must recompute phase from scratch (not just the
            // special-cased quest above) - otherwise phases only ever get refreshed on next
            // login/zone-change/quest-abandon, and visuals (e.g. the Dark Portal backdrop)
            // stay stuck showing an earlier stage's phase until then.
            if (p_Player->GetZoneId() == TanaanZones::ZoneTanaanJungle)
                UpdatePhaseMask(p_Player);
        }

        void OnObjectiveValidate(Player* p_Player, uint32 p_QuestId, uint32 p_ObjectiveId) override
        {
			if (p_QuestId == TanaanQuests::QuestThePortalPower && p_ObjectiveId == TanaanQuestObjectives::ObjEnterGulDanPrison)
			{
				p_Player->PlayScene(TanaanSceneObjects::SceneGulDanReavel, p_Player);
			}
        }
};

/// Tanaan entering
class playerScript_add_tanaan_for_max_level : public PlayerScript
{
    public:
        playerScript_add_tanaan_for_max_level() : PlayerScript("playerScript_add_tanaan_for_max_level") { }

		void OnLogin(Player* p_Player) override
		{
			TC_LOG_ERROR("scripts.tanaan", "[ TANAAN DEBUG ] OnLogin: Player %s (GUID %u), Level %u, Map %u, Zone %u, Quest 34398 status before check = %u",
				p_Player->GetName(), p_Player->GetGUIDLow(), p_Player->getLevel(), p_Player->GetMapId(), p_Player->GetZoneId(),
				p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor));

			if (p_Player->getLevel() >= 90 && p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor) == QUEST_STATUS_NONE)
			{
				if (const Quest* l_StartDraenor = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestStartDraenor))
				{
					TC_LOG_ERROR("scripts.tanaan", "[ TANAAN DEBUG ] OnLogin: calling AddQuest(34398) for Player %s (GUID %u)",
						p_Player->GetName(), p_Player->GetGUIDLow());

					p_Player->AddQuest(l_StartDraenor, nullptr);

					TC_LOG_ERROR("scripts.tanaan", "[ TANAAN DEBUG ] OnLogin: Quest 34398 status after AddQuest = %u",
						p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor));
				}
				else
				{
					TC_LOG_ERROR("scripts.tanaan", "[ TANAAN DEBUG ] OnLogin: sObjectMgr->GetQuestTemplate(34398) returned NULL - quest_template row missing/not loaded!");
				}
			}
        }

		void OnLevelChanged(Player* p_Player, uint8 p_OldLevel) override
		{
			TC_LOG_ERROR("scripts.tanaan", "[ TANAAN DEBUG ] OnLevelChanged: Player %s (GUID %u), OldLevel %u, NewLevel %u",
				p_Player->GetName(), p_Player->GetGUIDLow(), p_OldLevel, p_Player->getLevel());

			if (p_Player->getLevel() >= 90 && p_OldLevel < 90 && p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor) == QUEST_STATUS_NONE)
			{
				if (const Quest* l_StartDraenor = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestStartDraenor))
					p_Player->AddQuest(l_StartDraenor, nullptr);
			}
		}
};

/// 1265 - Tanaan Map
class map_dark_portal_entrance : public WorldMapScript
{
    public:
        map_dark_portal_entrance() : WorldMapScript("map_dark_portal_entrance", TanaanZones::MapTanaan) { }

        void OnPlayerEnter(Map* p_Map, Player* /*p_Player*/) override 
		{ 
			p_Map->SetObjectVisibility(350.0f); 
		}
};

/// Restores every static NPC this file permanently hides via
/// _invisibilityPlayerList, if the player abandons the quest that hid it -
/// otherwise it stays hidden forever and the quest can never be
/// re-accepted. CreatureScript has no per-creature OnQuestAbandon hook, so
/// this uses the GUID captured at hide time (same pattern as the other
/// scene-hide trackers in this file, e.g. playerScript_a_potential_ally)
/// instead of a fresh proximity search, which could grab the wrong instance.
class playerScript_tanaan_hide_restore : public PlayerScript
{
    public:
        playerScript_tanaan_hide_restore() : PlayerScript("playerScript_tanaan_hide_restore") { }

        // Cost of War (34420)
        std::map<uint64, uint64> m_KhadgarGuid;
        std::map<uint64, uint64> m_ThrallGuid;
        std::map<uint64, uint64> m_CordanaGuid;
        std::map<uint64, uint64> m_MaraadGuid;
        // Blaze of Glory (34422) - the near 78559 instance hidden on grant
        std::map<uint64, uint64> m_BlazeOfGloryKhadgarGuid;
        // Bled Dry (34421 Horde / 35240 Ally) - whichever faction giver was hidden
        std::map<uint64, uint64> m_BledDryGiverGuid;
        // Vengeance for the Fallen (35241/35242) - whichever faction giver was hidden
        std::map<uint64, uint64> m_VengeanceGiverGuid;
        // A Potential Ally (34427/34478) - the Khadgar-bridge (78560) instance
        // hidden on accept. NOT permanent: this same NPC (78560) is also the
        // starter for Kill Your Hundred (34429), the very next quest in the
        // chain, so this must come back on either abandon OR reward, not stay
        // hidden forever like the other cases above.
        std::map<uint64, uint64> m_APotentialAllyKhadgarGuid;
        // Yrel (34434/34740) - the static 79794 instance hidden on accept
        std::map<uint64, uint64> m_YrelGuid;
        // Battle of the Forge (34439) - static Cordana (78430) hidden on
        // accept. Permanent/safe: the ender is a different NPC (78996).
        std::map<uint64, uint64> m_BattleOfTheForgeGuid;

        static void Restore(Player* p_Player, std::map<uint64, uint64>& p_Map)
        {
            auto l_Itr = p_Map.find(p_Player->GetGUID());
            if (l_Itr == p_Map.end())
                return;

            if (Creature* l_Creature = Unit::GetCreature(*p_Player, l_Itr->second))
            {
                l_Creature->RemovePlayerFromPersonnalInvisibilityList(p_Player->GetGUID());
                l_Creature->UpdateObjectVisibility(true);
            }

            p_Map.erase(l_Itr);
        }

        void OnQuestAbandon(Player* p_Player, Quest const* p_Quest) override
        {
            if (!p_Player || !p_Quest)
                return;

            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestCostOfWar:
                    Restore(p_Player, m_KhadgarGuid);
                    Restore(p_Player, m_ThrallGuid);
                    Restore(p_Player, m_CordanaGuid);
                    Restore(p_Player, m_MaraadGuid);
                    break;
                case TanaanQuests::QuestBlazeOfGlory:
                    Restore(p_Player, m_BlazeOfGloryKhadgarGuid);
                    break;
                case TanaanQuests::QuestBledDryHorde:
                case TanaanQuests::QuestBledDryAlly:
                    Restore(p_Player, m_BledDryGiverGuid);
                    break;
                case TanaanQuests::QuestVengeanceForTheFallenAlly:
                case TanaanQuests::QuestVengeanceForTheFallenHorde:
                    Restore(p_Player, m_VengeanceGiverGuid);
                    break;
                case TanaanQuests::QuestAPotentialAlly:
                case TanaanQuests::QuestAPotentialAllyHorde:
                    Restore(p_Player, m_APotentialAllyKhadgarGuid);
                    break;
                case TanaanQuests::QuestYrelTanaan:
                case TanaanQuests::QuestYrelHorde:
                    Restore(p_Player, m_YrelGuid);
                    break;
                case TanaanQuests::QuestTheBattleOfTheForge:
                    Restore(p_Player, m_BattleOfTheForgeGuid);
                    break;
                default:
                    break;
            }
        }

        void OnQuestReward(Player* p_Player, Quest const* p_Quest) override
        {
            if (!p_Player || !p_Quest)
                return;

            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestAPotentialAlly:
                case TanaanQuests::QuestAPotentialAllyHorde:
                    Restore(p_Player, m_APotentialAllyKhadgarGuid);
                    break;
                default:
                    break;
            }
        }
};
playerScript_tanaan_hide_restore* g_TanaanHideRestorePlayerScript = nullptr;

/// Archmage Khadgar - 78558/78559 (Main quest giver/taker)
class npc_archmage_khadgar : public CreatureScript
{
    public:
        npc_archmage_khadgar() : CreatureScript("npc_archmage_khadgar")
        {
        }

        bool OnQuestReward(Player* p_Player, Creature* p_Creature, const Quest* p_Quest, uint32 /*p_Option*/) override
        {
            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestCostOfWar:
                {
                    if (Quest const* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestBlazeOfGlory))
                        p_Player->AddQuest(l_Quest, p_Creature);

                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseAltarGroup | TanaanPhases::PhaseAriokAltar);
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseGroupHouse);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                    // Entry 78559 has two separate static spawns in Tanaan.
                    // Blaze of Glory is force-granted above using whichever
                    // one the player just turned Cost of War in to (this
                    // p_Creature) - but the quest's real, tracked turn-in
                    // point is the OTHER 78559 spawn, further away. Hiding
                    // this one stops the player from completing it on the
                    // spot and forces them to travel to the tracked location,
                    // matching the intended flow. Safe/permanent since this
                    // exact spawn is never referenced again afterwards.
                    p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                    p_Creature->DestroyForPlayer(p_Player);

                    // So it comes back if Blaze of Glory is abandoned - see
                    // playerScript_tanaan_hide_restore above.
                    if (g_TanaanHideRestorePlayerScript)
                        g_TanaanHideRestorePlayerScript->m_BlazeOfGloryKhadgarGuid[p_Player->GetGUID()] = p_Creature->GetGUID();

                    // Next quest was already force-added above (AddQuest), so returning
                    // true here is correct - it stops the client from ALSO trying to
                    // auto-offer it a second time.
                    return true;
                }
                case TanaanQuests::QuestBledDryAlly:
                case TanaanQuests::QuestBledDryHorde:
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseEasternCageHorde | TanaanPhases::PhaseSouthernCageHorde | TanaanPhases::PhaseEasternCageAlly | TanaanPhases::PhaseSouthernCageAlly);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    // Nothing was force-added here - return false so the client still
                    // auto-offers whatever quest Khadgar has next, instead of requiring
                    // the player to close and reopen his gossip manually.
                    return false;
                }
                case TanaanQuests::QuestBlazeOfGlory:
                {
                    if (Quest const* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestAltarAltercation))
                        p_Player->AddQuest(l_Quest, nullptr);

                    return true;
                }

                default:
                    // Was `return true` unconditionally here (via fallthrough), which
                    // silently suppressed the client's normal "offer the next available
                    // quest automatically after turn-in" behavior for every quest this
                    // switch doesn't explicitly handle - e.g. Onslaught's End. Nothing
                    // else here force-adds a follow-up quest, so `false` is correct: it
                    // lets that default chaining happen instead of requiring the player
                    // to close the window and re-click Khadgar.
                    return false;
            }
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, Quest const* p_Quest) override
        {
            switch (p_Quest->GetQuestId())
            {
				case TanaanQuests::QuestAzerothLastStand:
				{
					p_Creature->AI()->Talk(0);
					break;
				}
                case TanaanQuests::QuestCostOfWar:
                {
                    uint32 l_AddBits = 0;

                    if (p_Player->GetTeamId() == TEAM_ALLIANCE)
                        l_AddBits = TanaanPhases::PhaseEasternCageAlly | TanaanPhases::PhaseSouthernCageAlly | TanaanPhases::PhaseQuestGiversAlly;
                    else if (p_Player->GetTeamId() == TEAM_HORDE)
                        l_AddBits = TanaanPhases::PhaseEasternCageHorde | TanaanPhases::PhaseSouthernCageHorde | TanaanPhases::PhaseQuestGiversHorde;

                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (l_AddBits);
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseEscortGroup);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    p_Player->PlayScene(TanaanSceneObjects::SceneCostOfWarEscort, p_Player);

                    // Scene 806 ("Running Away") spawns its own temporary
                    // Khadgar/Cordana/Thrall scene-actors for this player and has
                    // them run off - verified via the client's own SceneScript.db2
                    // Lua source (khadgar/cordana/thrall = SpawnSceneActor(...)).
                    // Retail shows only one instance of each at a time during this
                    // scene (per direct in-game observation), so the real, static
                    // NPCs need to be hidden from just this one player for the
                    // scene's duration - every other player keeps seeing them
                    // normally. Restored by the matching UpdateAI timer branch
                    // below (same 32s window already used for PhaseGroupHouse).
                    auto l_HideForScene = [p_Player](Creature* p_Static)
                    {
                        if (!p_Static)
                            return;

                        p_Static->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                        // Adding to the list alone only changes what canSeeOrDetect()
                        // returns on the NEXT visibility pass - without an immediate
                        // push, the client keeps rendering the already-created object
                        // until some unrelated update happens to run. Force it now so
                        // the real NPC disappears the instant the scene starts.
                        p_Static->DestroyForPlayer(p_Player);
                    };

                    // Khadgar and Cordana are hidden permanently - neither is
                    // needed at this exact spot again. Thrall and Maraad are
                    // only hidden for the scene's ~32s duration (see the
                    // matching UpdateAI restore below) since both are also
                    // the start/end NPC for "Prepare for Battle" later on.
                    l_HideForScene(p_Creature);
                    Creature* l_Thrall = GetClosestCreatureWithEntry(p_Player, TanaanCreatures::NpcThrallTanaanBoats, 20.0f);
                    Creature* l_Cordana = GetClosestCreatureWithEntry(p_Player, TanaanCreatures::NpcCordanaFelsong, 20.0f);
                    Creature* l_Maraad = GetClosestCreatureWithEntry(p_Player, TanaanCreatures::NpcVindicatorMaraad, 20.0f);
                    l_HideForScene(l_Thrall);
                    l_HideForScene(l_Cordana);
                    l_HideForScene(l_Maraad);

                    // So all four come back if the quest is abandoned - see
                    // playerScript_tanaan_hide_restore above.
                    if (g_TanaanHideRestorePlayerScript)
                    {
                        g_TanaanHideRestorePlayerScript->m_KhadgarGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
                        if (l_Thrall)
                            g_TanaanHideRestorePlayerScript->m_ThrallGuid[p_Player->GetGUID()] = l_Thrall->GetGUID();
                        if (l_Cordana)
                            g_TanaanHideRestorePlayerScript->m_CordanaGuid[p_Player->GetGUID()] = l_Cordana->GetGUID();
                        if (l_Maraad)
                            g_TanaanHideRestorePlayerScript->m_MaraadGuid[p_Player->GetGUID()] = l_Maraad->GetGUID();
                    }

                    p_Player->PlayerTalkClass->SendCloseGossip();
                    break;
                }
                default:
                    break;
            }
            return true;
        }

        bool OnGossipHello(Player* p_Player, Creature* p_Creature) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestStartDraenor) == QUEST_STATUS_COMPLETE)
            {
                const Quest* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestStartDraenor);
                p_Player->RewardQuest(l_Quest, 0, p_Creature);
            }

            if (p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_NONE &&
                p_Player->GetQuestStatus(TanaanQuests::QuestBlazeOfGlory) == QUEST_STATUS_REWARDED)
            {
                if (Quest const* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestAltarAltercation))
                    p_Player->AddQuest(l_Quest, nullptr);
            }

            // Blaze of Glory is normally only force-added once, from Cost of
            // War's OnQuestReward - if the player abandoned it since, there
            // was no path back to it at all. Re-grant it here and re-hide
            // this same 78559 instance (see the identical block in
            // OnQuestReward above) so the fix still applies after an
            // abandon+reaccept cycle.
            if (p_Player->GetQuestStatus(TanaanQuests::QuestBlazeOfGlory) == QUEST_STATUS_NONE &&
                p_Player->GetQuestStatus(TanaanQuests::QuestCostOfWar) == QUEST_STATUS_REWARDED)
            {
                if (Quest const* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestBlazeOfGlory))
                    p_Player->AddQuest(l_Quest, p_Creature);

                p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                p_Creature->DestroyForPlayer(p_Player);

                if (g_TanaanHideRestorePlayerScript)
                    g_TanaanHideRestorePlayerScript->m_BlazeOfGloryKhadgarGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
            }

            p_Player->PrepareQuestMenu(p_Creature->GetGUID());
            p_Player->SEND_GOSSIP_MENU(1, p_Creature->GetGUID());

            return true;
        }

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_archmage_khadgarAI(creature);
        }

        struct npc_archmage_khadgarAI : public ScriptedAI
        {
            npc_archmage_khadgarAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eEvent
            {
                EventCheckPlayers = 1
            };

            std::map<uint64, uint32> m_PlayerTimers;
            std::set<uint64> m_PlayerGuids;

            void Reset() override
            {
                m_Events.Reset();
            }

            void SetGUID(uint64 p_Guid, int32 /*p_Id*/) override
            {
                if (std::find(m_PlayerGuids.begin(), m_PlayerGuids.end(), p_Guid) == m_PlayerGuids.end())
                    m_PlayerTimers.insert(std::make_pair(p_Guid, 32000));
                else
                    return;

                m_PlayerGuids.insert(p_Guid);
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (!m_PlayerTimers.empty())
                {
                    for (auto l_Itr = m_PlayerTimers.begin(); l_Itr != m_PlayerTimers.end(); l_Itr++)
                    {
                        Player* l_Player = me->GetPlayer(*me, l_Itr->first);

                        if (!l_Player)
                            continue;

                        if (!l_Itr->second)
                        {
                            l_Itr = m_PlayerTimers.erase(l_Itr);

                            if (l_Itr == m_PlayerTimers.end())
                                break;

                            continue;
                        }
                        else
                        {
                            if (l_Itr->second <= p_Diff)
                            {
                                l_Itr->second = 0;

                                {
                                    uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                                    l_RevertPhaseMask |= (TanaanPhases::PhaseGroupHouse);
                                    l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                                }

                                // Khadgar and Cordana stay hidden for this
                                // player permanently - neither is needed at
                                // this spot again. Thrall and Maraad are
                                // different: both are the start AND end NPC
                                // for "Prepare for Battle" (35005/35019)
                                // later in this same chain, so they must
                                // come back once this scene's 32s window
                                // ends, same as the original design.
                                if (g_TanaanHideRestorePlayerScript)
                                {
                                    playerScript_tanaan_hide_restore::Restore(l_Player, g_TanaanHideRestorePlayerScript->m_ThrallGuid);
                                    playerScript_tanaan_hide_restore::Restore(l_Player, g_TanaanHideRestorePlayerScript->m_MaraadGuid);
                                }
                            }
                            else
                                l_Itr->second -= p_Diff;
                        }
                    }
                }
            }
        };
};

/// 82188 - 81990 - 82007 - 82010 - 81994 - 82011 - 81997 - 82082 - 82191 - 82012 - 82014 - 82002 - 81996 - 81998 - 79062 - 81993 - 81995
/// 82001 - 82003 - 82004 - 82005 - 82008 - 82025 - 82016 - 82260 - 82264 - 82014 - 82009 - 82075 - 82017 - 82189 - 82263 - 82000
class npc_generic_tanaan_guardian : public CreatureScript
{
public:
	npc_generic_tanaan_guardian() : CreatureScript("npc_generic_tanaan_guardian") { }

	struct npc_generic_tanaan_guardianAI : public ScriptedAI
	{
		npc_generic_tanaan_guardianAI(Creature* creature) : ScriptedAI(creature), summons(creature) { }

		EventMap events;
		SummonList summons;

		Position enemySpawnPos;

		uint32 enemyId;
		uint8 enemyNumber;
		uint8 randomSpellIndex;

		enum Events
		{
			EVENT_CHECK_ENEMY = 1,
			EVENT_RESTORE_HEALTH = 2,
			EVENT_RANDOM_SPELL = 3
		};

		enum Spells
		{
			SPELL_RITUALIST_SPAWN = 158396
		};

		void Reset() override
		{
			me->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

			me->setFaction(2580);

			events.Reset();

			if (me->GetEntry() == TanaanCreatures::NpcArchon)
				me->CastSpell(me, 165720, true);  // Inner Fire

			if (me->GetEntry() == TanaanCreatures::NpcBarbery)
				me->CastSpell(me, 165739, true);  // Power Word: Fortitude

			if (me->GetEntry() == TanaanCreatures::NpcNorthpaul)
				me->AddAura(165767, me);  // Shadowform

			if (me->GetEntry() == TanaanCreatures::NpcYoori)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcQiana)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcMaelgwyn)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcAstrylian)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcKengtus)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcDarragh)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcMoonalli)
				me->CastSpell(me, 165754, true);  // Mark of the Wild

			if (me->GetEntry() == TanaanCreatures::NpcKengtus)
				me->AddAura(24858, me);  // Moonkin Form

			// No mana cost
			switch (me->GetEntry())
			{
				case TanaanCreatures::NpcQiana:
				case TanaanCreatures::NpcShoju:
				case TanaanCreatures::NpcMonishot:
				case TanaanCreatures::NpcEd:
				case TanaanCreatures::NpcRyii:
				case TanaanCreatures::NpcLupas:
				case TanaanCreatures::NpcRacy:
					break;
				default:
					me->AddAura(83458, me);
					break;
			}

			if (me->GetEntry() == TanaanCreatures::NpcQiana)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcHaomi)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcFelguard)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcMonishot)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcEd)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcLupas)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcRyii)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcRacy)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcRainiara)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcRoague)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcFelguard)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcImp)
				me->AddAura(182274, me);  // Energy

			if (me->GetEntry() == TanaanCreatures::NpcAstrylian)
				me->CastSpell(me, 165771, true);  // Thorns

			if (me->GetEntry() == TanaanCreatures::NpcCorselle)
				me->CastSpell(me, 165747, true);  // Blessing of Might

			if (me->GetEntry() == TanaanCreatures::NpcCorselle)
				me->AddAura(165746, me);  // Retribution Aura

			if (me->GetEntry() == TanaanCreatures::NpcCorselle)
				me->CastSpell(me, 165745, true);  // Seal of Truth

			if (me->GetEntry() == TanaanCreatures::NpcAgios)
				me->CastSpell(me, 165713, true);  // Blessing of Kings

			if (me->GetEntry() == TanaanCreatures::NpcDurphorn)
				me->CastSpell(me, 165713, true);  // Blessing of Kings

			if (me->GetEntry() == TanaanCreatures::NpcAgios)
				me->AddAura(165712, me);  // Devotion Aura

			if (me->GetEntry() == TanaanCreatures::NpcDurphorn)
				me->AddAura(165712, me);  // Devotion Aura

			if (me->GetEntry() == TanaanCreatures::NpcFutz)
				me->CastSpell(me, 165723, true);  // Battle Shout

			if (me->GetEntry() == TanaanCreatures::NpcAriokVanguard)
				me->CastSpell(me, 165723, true);  // Battle Shout

			if (me->GetEntry() == TanaanCreatures::NpcMumper)
				me->CastSpell(me, 165723, true);  // Battle Shout

			if (me->GetEntry() == TanaanCreatures::NpcElaynea)
				me->CastSpell(me, 165723, true);  // Battle Shout

			if (me->GetEntry() == TanaanCreatures::NpcFutz)
				me->CastSpell(me, 122990, true);  // Battle Stance

			if (me->GetEntry() == TanaanCreatures::NpcEtubrute)
				me->CastSpell(me, 122990, true);  // Battle Stance

			if (me->GetEntry() == TanaanCreatures::NpcAriokVanguard)
				me->CastSpell(me, 122990, true);  // Battle Stance

			if (me->GetEntry() == TanaanCreatures::NpcMumper)
				me->CastSpell(me, 122990, true);  // Battle Stance

			if (me->GetEntry() == TanaanCreatures::NpcElaynea)
				me->CastSpell(me, 122990, true);  // Battle Stance

			if (me->GetEntry() == TanaanCreatures::NpcOlin)
				me->CastSpell(me, 165750, true);  // Commanding Shout

			if (me->GetEntry() == TanaanCreatures::NpcEtubrute)
				me->CastSpell(me, 165750, true);  // Commanding Shout

			if (me->GetEntry() == TanaanCreatures::NpcOlin)
				me->CastSpell(me, 41101, true);  // Defensive Stance

			if (me->GetEntry() == TanaanCreatures::NpcTurkina)
				me->CastSpell(me, 165762, true);  // Horn of Winter

			if (me->GetEntry() == TanaanCreatures::NpcMoriccalas)
				me->CastSpell(me, 165762, true);  // Horn of Winter

			if (me->GetEntry() == TanaanCreatures::NpcTore)
				me->CastSpell(me, 165762, true);  // Horn of Winter

			if (me->GetEntry() == TanaanCreatures::NpcBonesaw)
				me->CastSpell(me, 165762, true);  // Horn of Winter

			if (me->GetEntry() == TanaanCreatures::NpcTurkina)
				me->CastSpell(me, 48265, true);   // Unholy Presence

			if (me->GetEntry() == TanaanCreatures::NpcMoriccalas)
				me->CastSpell(me, 48263, true);   // Blood Presence

			if (me->GetEntry() == TanaanCreatures::NpcTore)
				me->CastSpell(me, 48266, true);   // Frost Presence

			if (me->GetEntry() == TanaanCreatures::NpcBonesaw)
				me->CastSpell(me, 48266, true);   // Frost Presence

			if (me->GetEntry() == TanaanCreatures::NpcAnruin)
				me->CastSpell(me, 165735, true);  // Fel Armor

			if (me->GetEntry() == TanaanCreatures::NpcNevo)
				me->CastSpell(me, 165735, true);  // Fel Armor

			if (me->GetEntry() == TanaanCreatures::NpcChalle)
				me->CastSpell(me, 165743, true);  // Frost Armor

			if (me->GetEntry() == TanaanCreatures::NpcMalothas)
				me->CastSpell(me, 79849, true);   // Molten Armor	

			if (me->GetEntry() == TanaanCreatures::NpcAlya)
				me->CastSpell(me, 164309, true);  // Mage Armor

			if (me->GetEntry() == TanaanCreatures::NpcThrend)
				me->CastSpell(me, 165773, true);  // Earth Shield

			if (me->GetEntry() == TanaanCreatures::NpcMiserain)
				me->CastSpell(me, 115921, true);  // Legacy of the Emperor

			if (me->GetEntry() == TanaanCreatures::NpcHaomi)
				me->CastSpell(me, 115921, true);  // Legacy of the Emperor

			switch (me->GetEntry())
			{
				case TanaanCreatures::NpcAlya:
				case TanaanCreatures::NpcArchon:
					enemyId = TanaanCreatures::NpcShadowRitualist;
					break;
				default:
					enemyId = TanaanCreatures::NpcIronGrunt;
					break;
			}

			// Number of enemies
			switch (me->GetEntry())
			{
				case TanaanCreatures::NpcBonesaw:
				case TanaanCreatures::NpcHaomi:
				case TanaanCreatures::NpcDarragh:
				case TanaanCreatures::NpcAstrylian:
				case TanaanCreatures::NpcArnold:
				case TanaanCreatures::NpcAgios:
					enemyNumber = 3;
					break;
				case TanaanCreatures::NpcThrend:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcEtubrute:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcQiana:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcAriokVanguard:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcShoju:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcRacy:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcNorthpaul:
					enemyNumber = 1;
					break;
				case TanaanCreatures::NpcRainiara:
					enemyNumber = 0;
					break;
				default:
					enemyNumber = 2;
					break;
			}

			randomSpellIndex = 0;

			events.ScheduleEvent(EVENT_CHECK_ENEMY, 1000);
			events.ScheduleEvent(EVENT_RESTORE_HEALTH, 10000);

			// Casters should use spells more often
			switch (me->GetEntry())
			{
				case TanaanCreatures::NpcChalle:
				case TanaanCreatures::NpcArchon:
				case TanaanCreatures::NpcKengtus:
				case TanaanCreatures::NpcMoonalli:
				case TanaanCreatures::NpcYoori:
				case TanaanCreatures::NpcNevo:
				case TanaanCreatures::NpcAnruin:
				case TanaanCreatures::NpcBarbery:
				case TanaanCreatures::NpcAlya:
				case TanaanCreatures::NpcDarragh:
				case TanaanCreatures::NpcThrend:
				case TanaanCreatures::NpcNorthpaul:
					events.ScheduleEvent(EVENT_RANDOM_SPELL, urand(4000, 5000));
					break;
				case TanaanCreatures::NpcEd:
				case TanaanCreatures::NpcMonishot:
				case TanaanCreatures::NpcRainiara:
					events.ScheduleEvent(EVENT_RANDOM_SPELL, urand(1500, 2500));
					break;
				default:
					events.ScheduleEvent(EVENT_RANDOM_SPELL, urand(6000, 8000));
					break;
			}
		}

		bool IsEscalierVangard()
		{
			return me->GetEntry() == TanaanCreatures::NpcMumper || me->GetEntry() == TanaanCreatures::NpcMoriccalas;
		}

		void SpawnEnemy()
		{
			enemySpawnPos = me->GetHomePosition();

			if (IsEscalierVangard())
			{
				// TODO
				return;
			}

			if (enemyId == TanaanCreatures::NpcShadowRitualist)
				GetRandPosFromCenterInDist(me, frand(3.0f, 7.0f), enemySpawnPos);
			else
				GetPositionWithDistInOrientation(me, 2.0f, me->GetOrientation() + frand(-3.0f, 3.0f), enemySpawnPos);

			if (TempSummon* enemy = me->SummonCreature(enemyId, enemySpawnPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000))
			{
				if (enemyId == TanaanCreatures::NpcShadowRitualist)
					enemy->CastSpell(enemy, SPELL_RITUALIST_SPAWN, true);

				//ennemy->SetPlayerDamageReq(ennemy->GetHealth() / 10);
				enemy->Attack(me, enemyId != TanaanCreatures::NpcShadowRitualist);
			}
		}

		void JustSummoned(Creature* summon) override
		{
			summons.Summon(summon);
		}

		void SummonedCreatureDespawn(Creature* summon) override
		{
			summons.Despawn(summon);
			events.ScheduleEvent(EVENT_CHECK_ENEMY, urand(0, 10000));
		}

		void DamageTaken(Unit* p_DoneBy, uint32& damage)
		{
			if (p_DoneBy->ToCreature())
			{
				if (me->GetHealth() <= damage || me->GetHealthPct() <= 80.0f)
					damage = 0;
			}
		}

		void EnterCombat(Unit* p_Attacker) override
		{
			switch (me->GetEntry())
			{
				case TanaanCreatures::NpcRoague:
				case TanaanCreatures::NpcLupas:
				case TanaanCreatures::NpcRyii:
				case TanaanCreatures::NpcRacy:
				case TanaanCreatures::NpcShoju:
					me->SetAttackTime(WeaponAttackType::BaseAttack, 1200 + urand(0, 450));
					break;
				case TanaanCreatures::NpcEd:
				case TanaanCreatures::NpcRainiara:
					me->SetAttackTime(WeaponAttackType::RangedAttack, 1200 + urand(0, 450));
					!me->haveOffhandWeapon();
					break;
				default:
					me->SetAttackTime(WeaponAttackType::RangedAttack, 2000 + urand(0, 450));
					!me->haveOffhandWeapon();
					break;
			}
		}

		void UpdateAI(uint32 diff) override
		{
			events.Update(diff);

			while (uint32 eventId = events.ExecuteEvent())
			{
				switch (eventId)
				{
					case EVENT_CHECK_ENEMY:
					{
						uint8 currentEnemyNumber = summons.size();
						while (currentEnemyNumber++ < enemyNumber)
							SpawnEnemy();

						break;
					}
					case EVENT_RESTORE_HEALTH:
					{
						me->SetFullHealth();
						events.ScheduleEvent(EVENT_RESTORE_HEALTH, 10000);
						break;
					}
					case EVENT_RANDOM_SPELL:
					{
						uint32 spellId = me->GetCreatureTemplate()->spells[randomSpellIndex];

						Unit* target;

						if (!spellId)
						{
							randomSpellIndex = 0;
							spellId = me->GetCreatureTemplate()->spells[randomSpellIndex];
						}

						if (!spellId)
							break;

						if (++randomSpellIndex > 8)
							randomSpellIndex = 0;

						if (spellId == 165752 || 165753 || 165772 || 165718 || 165737 || 165510 || 165131 || 165129
							|| 165128) // Healing Spells
						{
							std::list<Unit*> targetList;

							Trinity::AnyFriendlyUnitInObjectRangeCheck l_Ucheck(me, me, 30.0f);
							Trinity::UnitListSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> l_Searcher(me, targetList, l_Ucheck);
							me->VisitNearbyObject(30.0f, l_Searcher);
							Trinity::Containers::RandomResizeList(targetList, 1);

							for (auto itr : targetList)
							{
								me->CastSpell(itr, spellId, false);
							}
							
						}
						else DoCastVictim(spellId);

						// Casters should use spells more often
						switch (me->GetEntry())
						{
							case TanaanCreatures::NpcChalle:
							case TanaanCreatures::NpcArchon:
							case TanaanCreatures::NpcKengtus:
							case TanaanCreatures::NpcMoonalli:
							case TanaanCreatures::NpcYoori:
							case TanaanCreatures::NpcNevo:
							case TanaanCreatures::NpcAnruin:
							case TanaanCreatures::NpcBarbery:
							case TanaanCreatures::NpcAlya:
							case TanaanCreatures::NpcDarragh:
							case TanaanCreatures::NpcThrend:
							case TanaanCreatures::NpcNorthpaul:
								events.ScheduleEvent(EVENT_RANDOM_SPELL, urand(4000, 5000));
								break;
							case TanaanCreatures::NpcEd:
							case TanaanCreatures::NpcMonishot:
							case TanaanCreatures::NpcRainiara:
								events.ScheduleEvent(EVENT_RANDOM_SPELL, urand(500, 1500));
								break;
							default:
								events.ScheduleEvent(EVENT_RANDOM_SPELL, urand(6000, 8000));
								break;
						}
						break;
					}
				}
			}

			if (me->HasUnitState(UNIT_STATE_CASTING) || !UpdateVictim())
				return;

			DoMeleeAttackIfReady();
		}
	};

	CreatureAI* GetAI(Creature* creature) const override
	{
		return new npc_generic_tanaan_guardianAI(creature);
	}
};

/// 78883 - Iron Grunt (enemy)
class npc_iron_grunt : public CreatureScript
{
    public:
        npc_iron_grunt() : CreatureScript("npc_iron_grunt") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_iron_gruntAI(creature);
        }

        struct npc_iron_gruntAI : public ScriptedAI
        {
            npc_iron_gruntAI(Creature* creature) : ScriptedAI(creature) { }

            Position m_Pos;
            bool m_HasReset;

            enum eCreatureIds
            {
                Moriccalas = 1,
                Mumper     = 2
            };

            void Reset() override
            {
                m_HasReset = false;

                if (m_HasReset)
                    return;

                me->SetReactState(REACT_AGGRESSIVE);

                m_Pos = me->GetHomePosition();

                if (!me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

                if (this->CheckPosition(eCreatureIds::Moriccalas))
                {
                    if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

                    me->GetMotionMaster()->MoveCharge(4094.678467f, -2318.3186f, 64.6841f, 10.0f, 1);
                    me->SetReactState(REACT_PASSIVE);
                    me->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
                }
                else if (this->CheckPosition(eCreatureIds::Mumper))
                {
                    if (!me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

                    me->GetMotionMaster()->MoveCharge(4037.468750f, -2318.861816f, 64.682114f, 10.0f, 1);
                    me->SetReactState(REACT_PASSIVE);
                    me->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
                }

                m_HasReset = true;
            }

            bool CheckPosition(uint8 p_Id)
            {
                switch (p_Id)
                {
                    case eCreatureIds::Moriccalas:
                    {
                        if ((m_Pos.m_positionX <= 4091.0f && m_Pos.m_positionX >= 4090.0f) &&
                            (m_Pos.m_positionY >= -2325.0f && m_Pos.m_positionY <= -2324.0f))
                            return true;
                    }
                    case eCreatureIds::Mumper:
                    {
                        if ((m_Pos.m_positionX <= 4043.0f && m_Pos.m_positionX >= 4042.0f) &&
                            (m_Pos.m_positionY >= -2327.0f && m_Pos.m_positionY <= -2326.0f))
                            return true;
                    }
                    default:
                        break;
                }

                return false;
            }

            void EnterEvadeMode() override
            {
                m_HasReset = true;
                CreatureAI::EnterEvadeMode();
            }

            void MovementInform(uint32 p_Type, uint32 p_Id) override
            {
                if (p_Type != POINT_MOTION_TYPE)
                    return;

                if (this->CheckPosition(eCreatureIds::Moriccalas))
                {
                    switch (p_Id)
                    {
                        case 1:
                            me->GetMotionMaster()->MoveCharge(4078.83f, -2318.550293f, 64.69f, 10.0f, 2);
                            break;
                        case 2:
                            me->GetMotionMaster()->MoveCharge(4078.851563f, -2343.972656f, 76.311646f, 10.0f, 3);
                            break;
                        case 3:
                        {
                            if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC))
                                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);

                            me->SetReactState(REACT_AGGRESSIVE);
                            me->GetMotionMaster()->Clear();

                            if (Creature* l_Moriccalas = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcMoriccalas, 3.0f))
                                AttackStart(l_Moriccalas);

                            break;
                        }
                        default:
                            break;
                    }
                }
                else if (this->CheckPosition(eCreatureIds::Mumper))
                {
                    switch (p_Id)
                    {
						case 1:
							me->GetMotionMaster()->MoveCharge(4053.675293f, -2318.949463f, 64.685486f, 10.0f, 2);
							break;
                        case 2:
                            me->GetMotionMaster()->MoveCharge(4054.161377f, -2358.301025f, 85.735275f, 10.0f, 3);
                            break;
                        case 3:
                        {
                            if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC))
                                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);

                            me->SetReactState(REACT_AGGRESSIVE);
                            me->GetMotionMaster()->Clear();

                            if (Creature* l_Mumper = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcMumper, 3.0f))
                                AttackStart(l_Mumper);

                            break;
                        }
                        default:
                            break;
                    }
                }
            }
        };
};

/// 82484 - Iron Gronnling (enemy)
class npc_iron_gronnling : public CreatureScript
{
    public:
        npc_iron_gronnling() : CreatureScript("npc_iron_gronnling") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_iron_gronnlingAI(creature);
        }

        struct npc_iron_gronnlingAI : public ScriptedAI
        {
            npc_iron_gronnlingAI(Creature* creature) : ScriptedAI(creature) {}

            void Reset()
            {
                if (!me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE ||
                    !me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE)))
                {
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                }

                if (me->HasAura(TanaanSpells::SpellKnockthrough))
                    me->RemoveAura(TanaanSpells::SpellKnockthrough);
            }
        };
};

/// 300003 - Gul'Dan Trigger (Friendly)
class npc_gul_dan_trigger : public CreatureScript
{
    public:
        npc_gul_dan_trigger() : CreatureScript("npc_gul_dan_trigger") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_gul_dan_triggerAI(creature);
        }

        struct npc_gul_dan_triggerAI : public ScriptedAI
        {
            npc_gul_dan_triggerAI(Creature* creature) : ScriptedAI(creature) { }

            std::vector<uint64> l_GuidChecker;

            void MoveInLineOfSight(Unit* p_Unit) override
            {
                if (p_Unit->GetTypeId() != TYPEID_PLAYER)
                    return;

                Player* l_Player = p_Unit->ToPlayer();

                if (!l_Player || l_Player->GetPositionZ() > me->GetPositionZ() || !l_Player->isInFront(me))
                    return;

                if (l_Player->GetQuestStatus(TanaanQuests::QuestThePortalPower) == QUEST_STATUS_INCOMPLETE && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjEnterGulDanPrison) < 1)
                    l_Player->KilledMonsterCredit(TanaanKillCredits::CreditEnterGuldanPrison);
            }
        };
};

/// 300007 - Thaelin Trigger (Friendly)
class npc_thaelin_trigger : public CreatureScript
{
public:
	npc_thaelin_trigger() : CreatureScript("npc_thaelin_trigger") { }

	CreatureAI* GetAI(Creature* creature) const
	{
		return new npc_thaelin_triggerAI(creature);
	}

	struct npc_thaelin_triggerAI : public ScriptedAI
	{
		npc_thaelin_triggerAI(Creature* creature) : ScriptedAI(creature) { }

		std::vector<uint64> l_GuidChecker;

		void MoveInLineOfSight(Unit* p_Unit) override
		{
			if (p_Unit->GetTypeId() != TYPEID_PLAYER)
				return;

			Player* l_Player = p_Unit->ToPlayer();

			if (!l_Player || l_Player->GetPositionZ() > me->GetPositionZ() || !l_Player->isInFront(me))
				return;

			if (l_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_INCOMPLETE && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjSouthernSpireDisabled) < 1)
				l_Player->CastSpell(l_Player, 164677, true); // Thaelin Trigger Scene
		}
	};
};

/// 300008 - Hansel Trigger (Friendly)
class npc_hansel_trigger : public CreatureScript
{
public:
	npc_hansel_trigger() : CreatureScript("npc_hansel_trigger") { }

	CreatureAI* GetAI(Creature* creature) const
	{
		return new npc_hansel_triggerAI(creature);
	}

	struct npc_hansel_triggerAI : public ScriptedAI
	{
		npc_hansel_triggerAI(Creature* creature) : ScriptedAI(creature) { }

		std::vector<uint64> l_GuidChecker;

		void MoveInLineOfSight(Unit* p_Unit) override
		{
			if (p_Unit->GetTypeId() != TYPEID_PLAYER)
				return;

			Player* l_Player = p_Unit->ToPlayer();

			if (!l_Player || l_Player->GetPositionZ() > me->GetPositionZ() || !l_Player->isInFront(me))
				return;

			if (l_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_INCOMPLETE && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjNorthernSpireDisabled) < 1)
				l_Player->CastSpell(l_Player, 167689, true); // Hansel Trigger Scene
		}
	};
};

/// 81695 - Cho'gall
class npc_cho_gall_trigger : public CreatureScript
{
public:
	npc_cho_gall_trigger() : CreatureScript("npc_cho_gall_trigger") { }

	bool m_beenCastOnCho;

	struct npc_cho_gall_triggerAI : public ScriptedAI
	{
		npc_cho_gall_triggerAI(Creature* creature) : ScriptedAI(creature) { }

		std::vector<uint64> l_GuidChecker;

		void MoveInLineOfSight(Unit* p_Unit) override
		{
			if (p_Unit->GetTypeId() != TYPEID_PLAYER)
				return;

			Player* l_Player = p_Unit->ToPlayer();

			if (!l_Player || l_Player->GetPositionZ() > me->GetPositionZ() || !l_Player->isInFront(me))
				return;

			if (l_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_INCOMPLETE && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjNorthernSpireDisabled) < 1)
			{
				me->AI()->Talk(0);
				l_Player->SetCastOnTeron(true);
			}
		}
	};

	CreatureAI* GetAI(Creature* creature) const
	{
		return new npc_cho_gall_triggerAI(creature);
	}
};

/// 81696 - Teron'gor
class npc_teron_gor_trigger : public CreatureScript
{
public:
	npc_teron_gor_trigger() : CreatureScript("npc_teron_gor_trigger") { }

	enum eActions
	{
		StartDialogue = 0
	};

	struct npc_teron_gor_triggerAI : public ScriptedAI
	{
		npc_teron_gor_triggerAI(Creature* creature) : ScriptedAI(creature) { }

		std::vector<uint64> l_GuidChecker;

		EventMap m_Events;

		void Reset() override
		{
			m_Events.Reset();
			ClearDelayedOperations();
		}

		void MoveInLineOfSight(Unit* p_Unit) override
		{
			if (p_Unit->GetTypeId() != TYPEID_PLAYER)
				return;

			Player* l_Player = p_Unit->ToPlayer();

			if (!l_Player || l_Player->GetPositionZ() > me->GetPositionZ() || !l_Player->isInFront(me))
				return;

			if (l_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_INCOMPLETE && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjSouthernSpireDisabled) < 1)
				me->AI()->DoAction(eActions::StartDialogue);
		}

		void DoAction(int32 const p_Action) override
		{
			switch (p_Action)
			{
				case eActions::StartDialogue:
				{
					AddTimedDelayedOperation(0 * TimeConstants::IN_MILLISECONDS, [this]() -> void
					{
						Talk(0);
					});

					AddTimedDelayedOperation(4 * TimeConstants::IN_MILLISECONDS, [this]() -> void
					{
						Talk(1);
					});

					AddTimedDelayedOperation(9 * TimeConstants::IN_MILLISECONDS, [this]() -> void
					{
						Talk(2);
					});

					AddTimedDelayedOperation(14 * TimeConstants::IN_MILLISECONDS, [this]() -> void
					{
						Talk(3);
					});
				break;
				}
			}
		}

		void UpdateAI(uint32 const p_Diff) override
		{
			UpdateOperations(p_Diff);

			m_Events.Update(p_Diff);

			switch (m_Events.ExecuteEvent())
			{
			}
		}
	};

	CreatureAI* GetAI(Creature* creature) const
	{
		return new npc_teron_gor_triggerAI(creature);
	}

};

/// 82647 - Tormented Soul (enemy)
class npc_tormented_soul : public CreatureScript
{
    public:
        npc_tormented_soul() : CreatureScript("npc_tormented_soul") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tormented_soulAI(creature);
        }

        struct npc_tormented_soulAI : public ScriptedAI
        {
            npc_tormented_soulAI(Creature* creature) : ScriptedAI(creature) { }

            void Reset() override
            {
                me->setFaction(eFactions::FactionAggressive);
                me->AddAura(TanaanSpells::SpellAuraTormentedSoul, me);
            }

            void MoveInLineOfSight(Unit* p_Target) override
            {
                if (p_Target->GetTypeId() != TYPEID_PLAYER)
                    return;

                if (p_Target->ToPlayer()->GetQuestStatus(TanaanQuests::QuestThePortalPower) == QUEST_STATUS_INCOMPLETE && me->GetDistance(p_Target) <= 3.0f)
                    AttackStart(p_Target);
            }
        };
};

/// 78556 - Ariok
class npc_tanaan_ariok : public CreatureScript
{
    public:
        npc_tanaan_ariok() : CreatureScript("npc_tanaan_ariok") { }

        enum eDatas
        {
            ActionStartEscort = 1
        };

        bool OnGossipHello(Player* p_Player, Creature* p_Creature) override
        {
            // Fallback: Altar Altercation is normally only granted once, automatically, when
            // Blaze of Glory is rewarded (see npc_archmage_khadgar::OnQuestReward). A player who
            // abandons it afterward has no other way to get it back, since no NPC offers it
            // manually. Let Ariok re-offer it here if the prerequisite is already met.
            if (p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_NONE &&
                p_Player->GetQuestStatus(TanaanQuests::QuestBlazeOfGlory) == QUEST_STATUS_REWARDED)
            {
                if (Quest const* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestAltarAltercation))
                    p_Player->AddQuest(l_Quest, p_Creature);
            }

            if (p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_INCOMPLETE ||
                p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_FAILED)
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhaseAriokAltar);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                // Only grant the "Speak with Ariok" credit once - but always fall through to
                // re-summon the escort below, even on repeat gossips. The old early-return here
                // permanently blocked re-triggering the escort for anyone who needed a retry
                // (e.g. after abandoning/re-accepting the quest) once this credit was granted.
                if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjAriokGossip) < 1)
                    p_Player->KilledMonsterCredit(TanaanKillCredits::CreditAriokGossip);

                Position l_Pos;
                p_Creature->GetPosition(&l_Pos);

                // Every retry used to add another escort on top of the stuck ones (players ended up with
                // several Arioks standing in the same spot). Drop this player's previous escorts first.
                std::list<Creature*> l_OldEscorts;
                GetCreatureListWithEntryInGrid(l_OldEscorts, p_Player, p_Creature->GetEntry(), 250.0f);
                for (Creature* l_Old : l_OldEscorts)
                {
                    TempSummon* l_Summon = l_Old->ToTempSummon();
                    if (l_Summon && l_Summon->GetSummonerGUID() == p_Player->GetGUID())
                        l_Old->DespawnOrUnsummon();
                }

                if (Creature* l_Ariok = p_Player->SummonCreature(p_Creature->GetEntry(), l_Pos, TEMPSUMMON_MANUAL_DESPAWN))
                {

                    if (l_Ariok->GetAI())
                    {
                        l_Ariok->AI()->SetGUID(p_Player->GetGUID());
                        l_Ariok->AI()->DoAction(eDatas::ActionStartEscort);
                    }
                }
            }

            return true;
        }

        struct npc_tanaan_ariokAI : public ScriptedAI
        {
            npc_tanaan_ariokAI(Creature* creature) : ScriptedAI(creature) { }

            bool m_IsSummoned = false;
            uint64 m_PlayerGuid = 0;

            void Reset() override
            {
                // Reset() also runs on evade: an escort that got into a fight on the way used to lose
                // its player here and never move again. Keep the escort state for summons and resume.
                if (me->ToTempSummon() && m_IsSummoned && m_PlayerGuid)
                {
                    if (Player* l_Player = me->GetPlayer(*me, m_PlayerGuid))
                        me->GetMotionMaster()->MoveFollow(l_Player, 0.2f, 5.23f);
                    return;
                }

                m_IsSummoned = false;
                m_PlayerGuid = 0;
            }

            void SetGUID(uint64 p_Guid, int32 /*p_Index*/) override
            {
                m_PlayerGuid = p_Guid;
            }

            void DoAction(int32 const p_Action) override
            {
                if (p_Action == eDatas::ActionStartEscort && m_IsSummoned)
                {
                    if (me->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
                        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

                    if (m_PlayerGuid)
                    {
                        if (Player* p_Followed = me->GetPlayer(*me, m_PlayerGuid))
                            me->GetMotionMaster()->MoveFollow(p_Followed, 0.2f, 5.23f);
                    }
                }
            }

            void IsSummonedBy(Unit* /*p_Summoner*/) override
            {
                TC_LOG_ERROR("scripts.tanaan", "[ ARIOK ESCORT DEBUG ] IsSummonedBy() called on GUID %u - setting m_IsSummoned = true", me->GetGUIDLow());
                m_IsSummoned = true;
            }

            uint32 m_DebugLogTimer = 0;

            void UpdateAI(uint32 const p_Diff) override
            {
                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                if (m_DebugLogTimer <= p_Diff)
                {
                    m_DebugLogTimer = 2000;
                    Creature* l_BleedingCheck = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcBleedingHollowBloodchosen, 55.0f);
                    Creature* l_BleedingCheckDead = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcBleedingHollowBloodchosen, 55.0f, false);
                    TC_LOG_ERROR("scripts.tanaan", "[ ARIOK ESCORT DEBUG ] UpdateAI tick: GUID %u m_IsSummoned=%d m_PlayerGuid=%u Pos=(%.1f,%.1f,%.1f) MyPhase=%u FoundAliveOnly=%s FoundIgnoringAlive=%s%s",
                        me->GetGUIDLow(), m_IsSummoned, (uint32)m_PlayerGuid, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
                        me->GetPhaseMask(),
                        l_BleedingCheck ? "YES" : "NO",
                        l_BleedingCheckDead ? "YES" : "NO",
                        l_BleedingCheckDead ? (std::string(" TargetGUID=") + std::to_string(l_BleedingCheckDead->GetGUIDLow()) + " TargetAlive=" + (l_BleedingCheckDead->isAlive() ? "YES" : "NO") + " TargetPhase=" + std::to_string(l_BleedingCheckDead->GetPhaseMask())).c_str() : "");
                }
                else
                    m_DebugLogTimer -= p_Diff;

                if (m_IsSummoned)
                {
                    Player* l_Escorted = m_PlayerGuid ? me->GetPlayer(*me, m_PlayerGuid) : nullptr;

                    // Pathing to the altar breaks at one spot, where every escort stopped for good while
                    // the player went on alone. Once the player is well ahead, bring Ariok back to them.
                    if (l_Escorted && !me->isInCombat() && me->GetDistance(l_Escorted) > 30.0f)
                    {
                        me->NearTeleportTo(l_Escorted->GetPositionX(), l_Escorted->GetPositionY(), l_Escorted->GetPositionZ(), l_Escorted->GetOrientation());
                        me->GetMotionMaster()->MoveFollow(l_Escorted, 0.2f, 5.23f);
                    }

                    // alive=false: the Bloodchosen NPC is used purely as a positional marker for
                    // "arrived at the Bleeding Altar" - it is frequently dead (killed by ambient
                    // hostiles faster than it respawns) at the moment the escort arrives, and the
                    // default alive-only search was silently blocking completion forever.
                    // Also accept the escorted player reaching the altar, so a stuck escort can't block it.
                    Creature* l_Bleeding = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcBleedingHollowBloodchosen, 55.0f, false);
                    if (!l_Bleeding && l_Escorted)
                        l_Bleeding = GetClosestCreatureWithEntry(l_Escorted, TanaanCreatures::NpcBleedingHollowBloodchosen, 55.0f, false);

                    if (l_Bleeding)
                    {
                        me->GetMotionMaster()->Clear();

                        if (m_PlayerGuid)
                        {
                            if (Player* l_Player = me->GetPlayer(*me, m_PlayerGuid))
                            {
                                // Reaching the Bleeding Hollow Bloodchosen is the actual definition
                                // of "escorted Ariok to the Bleeding Altar" - this must not depend
                                // on how many Blood Ritual Orbs have been destroyed so far.
                                l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditAriokEscort, 1);

                                me->DespawnOrUnsummon();
                            }
                        }
                    }
                }
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_tanaan_ariokAI(creature);
        }
};

/// 78507 - Bleeding Hollow Savage
class npc_bleeding_hollow_sauvage : public CreatureScript
{
    public:
        npc_bleeding_hollow_sauvage() : CreatureScript("npc_bleeding_hollow_sauvage") { }

        struct npc_bleeding_hollow_sauvageAI : public ScriptedAI
        {
            npc_bleeding_hollow_sauvageAI(Creature* creature) : ScriptedAI(creature) { }

            void SpellHit(Unit* p_Caster, const SpellInfo* p_SpellInfo) override
            {
                if (p_SpellInfo->Id == TanaanSpells::SpellArcaneBarrage)
                {
                    p_Caster->DealDamage(me, me->GetHealth());
                    me->DespawnOrUnsummon();
                }
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_bleeding_hollow_sauvageAI(creature);
        }
};

/// 78560 - Archmage Khadgar
class npc_archmage_khadgar_bridge : public CreatureScript
{
    public:
        npc_archmage_khadgar_bridge() : CreatureScript("npc_archmage_khadgar_bridge") { }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override
        {
            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestKargatharProvingGrounds:
                {
                    Position const l_Pos = *p_Player;
                    p_Creature->CastSpell(p_Creature, TanaanSpells::SpellMeteorShower, false);

                    if (p_Creature->AI())
                    {
                        p_Creature->AI()->SetGUID(p_Player->GetGUID(), 1);
                        p_Creature->AI()->DoAction(TanaanActions::ActionTimerSummon);
                    }

                    if (g_BridgeDestructionPlayerScript)
                        g_BridgeDestructionPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneBridgeDestruction, 16, l_Pos);

                    break;
                }
                case TanaanQuests::QuestKillYourHundred:
                {
                    if (p_Creature->GetAI())
                    {
                        {
                            uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                            l_RevertPhaseMask &= ~(TanaanPhases::PhaseGroupKillYourHundred);
                            p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                        }

                        p_Creature->AI()->SetGUID(p_Player->GetGUID(), 2);
                        p_Creature->AI()->DoAction(TanaanActions::ActionEventSceneArena);
                    }
                    break;
                }
                case TanaanQuests::QuestAPotentialAlly:
                case TanaanQuests::QuestAPotentialAllyHorde:
                {
                    Position l_Pos;
                    p_Player->GetPosition(&l_Pos);

                    if (g_APotentialAllyPlayerScript)
                    {
                        auto l_Itr = g_APotentialAllyPlayerScript->m_PlayerSceneInstanceId.find(p_Player->GetGUID());
                        if (l_Itr != g_APotentialAllyPlayerScript->m_PlayerSceneInstanceId.end())
                        {
                            p_Player->CancelStandaloneScene(l_Itr->second);
                            g_APotentialAllyPlayerScript->m_PlayerSceneInstanceId.erase(l_Itr);
                        }

                        g_APotentialAllyPlayerScript->m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneRingOfFire, 16, l_Pos);
                    }

                    // Hide this same Khadgar (78560) for this player while the
                    // scene plays - restored on either abandon or reward of
                    // this quest (see playerScript_tanaan_hide_restore),
                    // since 78560 is also the starter for Kill Your Hundred,
                    // the next quest in this chain.
                    p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                    p_Creature->DestroyForPlayer(p_Player);

                    if (g_TanaanHideRestorePlayerScript)
                        g_TanaanHideRestorePlayerScript->m_APotentialAllyKhadgarGuid[p_Player->GetGUID()] = p_Creature->GetGUID();

                    break;
                }
                default:
                    break;
            }

            return true;
        }

        bool OnQuestReward(Player* p_Player, Creature* /*p_Creature*/, const Quest* p_Quest, uint32 /*p_Option*/) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestKargatharProvingGrounds)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (g_APotentialAllyPlayerScript)
                    g_APotentialAllyPlayerScript->m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneRingOfFire, 16, l_Pos);

                p_Player->SetPhaseMask(p_Player->GetPhaseMask(), true);

            }
            // Nothing here force-adds a follow-up quest, so return false (was
            // unconditionally true) to let the client auto-offer whatever quest is
            // next from this NPC instead of requiring a manual re-click.
            return false;
        }

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_archmage_khadgar_bridgeAI(creature);
        }

        struct npc_archmage_khadgar_bridgeAI : public ScriptedAI
        {
            npc_archmage_khadgar_bridgeAI(Creature* creature) : ScriptedAI(creature) {}

            uint32 m_DestroyTimer;
            uint64 m_PlayerAltarGuid;
            uint64 m_PlayerForSceneGuid;
            uint32 m_SceneTimer;

            void Reset() override
            {
                m_DestroyTimer       = 0;
                m_PlayerAltarGuid    = 0;
                m_SceneTimer         = 0;
                m_PlayerForSceneGuid = 0;

                if (!me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE || !me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE)))
                {
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                }

                if (me->HasAura(TanaanSpells::SpellKnockthrough))
                    me->RemoveAura(TanaanSpells::SpellKnockthrough);
            }

            void DoAction(const int32 p_Action) override
            {
                switch (p_Action)
                {
                    case TanaanActions::ActionTimerSummon:
                        m_DestroyTimer = 8000;
                        break;
                    case TanaanActions::ActionEventSceneArena:
                        m_SceneTimer = 13500;
                        break;
                    default:
                        break;
                }
            }

            void SetGUID(uint64 p_Guid, int32 p_Id) override
            {
                if (p_Id == 1)
                    m_PlayerAltarGuid = p_Guid;
                else if (p_Id == 2)
                    m_PlayerForSceneGuid = p_Guid;
            }

            void MoveInLineOfSight(Unit* p_Who) override
            {
                if (Player* l_Player = p_Who->ToPlayer())
                {
                    if (l_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_INCOMPLETE)
                    {
                        if (l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjBloodRitualOrbDestroyed) >= 3)
                            l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditFindKhadgarAtBridge, 1);
                    }
                }
            }

            void UpdateAI(uint32 const diff) override
            {
                if (m_DestroyTimer)
                {
                    if (m_DestroyTimer <= diff)
                    {
                        if (!m_PlayerAltarGuid)
                            return;

                        m_DestroyTimer = 0;
                        Position l_Pos;
                        me->GetPosition(&l_Pos);

                        if (Player* l_Player = me->GetPlayer(*me, m_PlayerAltarGuid))
                        {
                            l_Player->SummonCreature(TanaanCreatures::NpcArchmageKhadgarSum, l_Pos);
                            {
                                uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                                l_RevertPhaseMask &= ~(TanaanPhases::PhaseKhadgarBridge);
                                l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                            }
                        }
                    }
                    else
                        m_DestroyTimer -= diff;
                }

                if (m_SceneTimer)
                {
                    if (m_SceneTimer <= diff)
                    {
                        m_SceneTimer = 0;

                        if (Player* l_Player = me->GetPlayer(*me, m_PlayerForSceneGuid))
                        {
                            Position l_Pos = TanaanEnterKargathArena(l_Player);
                            if (g_KillYourHundredPlayerScript)
                                g_KillYourHundredPlayerScript->m_PlayerSceneFirstInstanceId[l_Player->GetGUID()] = l_Player->PlayStandaloneScene(TanaanSceneObjects::SceneEnterKarGathArena, 63, l_Pos);
                        }
                    }
                    else
                        m_SceneTimer -= diff;
                }
            }
        };
};

/// 80244 - Archmage Khadgar (summoned)
class npc_tanaan_khadgar_bridge : public CreatureScript
{
    public:
        npc_tanaan_khadgar_bridge() : CreatureScript("npc_tanaan_khadgar_bridge") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_khadgar_bridgeAI(creature);
        }

        struct npc_tanaan_khadgar_bridgeAI : public ScriptedAI
        {
            npc_tanaan_khadgar_bridgeAI(Creature* creature) : ScriptedAI(creature)
            {
                m_SpectatorGuid = 0;
                m_MovementTimer = 0;
            }

            uint64 m_SpectatorGuid;
            uint32 m_MovementTimer;

            void IsSummonedBy(Unit* p_Summoner) override
            {
                if (p_Summoner->GetTypeId() != TYPEID_PLAYER)
                    return;

                m_SpectatorGuid = p_Summoner->GetGUID();

                me->GetMotionMaster()->MovePoint(1, 4213.2266f, -2786.2f, 23.398f);
            }

            void MovementInform(uint32 p_Type, uint32 p_Id) override
            {
                if (p_Type != POINT_MOTION_TYPE)
                    return;

                if (p_Id == 1)
                    m_MovementTimer = 200;
                else
                {
                    Player* l_Player = sObjectAccessor->GetPlayer(*me, m_SpectatorGuid);

                    if (l_Player && !l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjFollowKhadgar))
                        l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditFollowKhadgar, 1);

                    me->DespawnOrUnsummon();
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (m_MovementTimer)
                {
                    if (m_MovementTimer <= p_Diff)
                    {
                        m_MovementTimer = 0;
                        me->GetMotionMaster()->MovePoint(2, 4229.7402f, -2812.96f, 17.2016f);
                    }
                    else
                        m_MovementTimer -= p_Diff;
                }
            }

        };
};

/// 83670 - Blood Ritual Orb
class npc_blood_ritual_orb : public CreatureScript
{
    public:
        npc_blood_ritual_orb() : CreatureScript("npc_blood_ritual_orb") { }

        bool OnGossipHello(Player* p_Player, Creature* p_Creature) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestAltarAltercation) == QUEST_STATUS_INCOMPLETE)
            {
                if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjBloodRitualOrbDestroyed) <= 2)
                {
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditBloodOrb, 1);
                    p_Creature->DespawnOrUnsummon();

                    if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjBloodRitualOrbDestroyed) == 3)
                    {
                        p_Player->PlayScene(TanaanSceneObjects::SceneKilRoggRevealed, p_Player);

                        {
                            uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                            l_RevertPhaseMask |= (TanaanPhases::PhaseGroupKillYourHundred | TanaanPhases::PhaseKhadgarBridge);
                            l_RevertPhaseMask &= ~(TanaanPhases::PhaseAltarGroup);
                            p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                        }

                        if (Creature* l_Ariok = GetClosestCreatureWithEntry(p_Player, TanaanCreatures::NpcAriok, 50.0f))
                            l_Ariok->DespawnOrUnsummon();
                    }
                }
            }

            return true;
        }
};

/// 79097 - Kargath Bladefist
class npc_kargath_bladefist : public CreatureScript
{
    public:
        npc_kargath_bladefist() : CreatureScript("npc_kargath_bladefist") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_kargath_bladefistAI(creature);
        }

        struct npc_kargath_bladefistAI : public ScriptedAI
        {
            npc_kargath_bladefistAI(Creature* creature) : ScriptedAI(creature) { }

            void Reset() override
            {
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            }

            void DoAction(int32 const p_Action) override
            {
                if (p_Action == TanaanActions::ActionSummonHandBrawler)
                {
                    std::list<Player*> l_PlayerList;
                    GetPlayerListInGrid(l_PlayerList, me, 80.0f);

                    TC_LOG_ERROR("scripts.tanaan", "[ KARGATH DEBUG ] ActionSummonHandBrawler fired, players in grid=%zu", l_PlayerList.size());

                    // Only keep the arena fed while someone in it still needs kills. The old loop looked
                    // at the first player in the grid only and broke out regardless, so a bystander
                    // listed first (e.g. someone already done) starved the actual quester.
                    bool l_Needed = false;
                    for (Player* l_Player : l_PlayerList)
                    {
                        if (l_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) == QUEST_STATUS_INCOMPLETE
                            && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena) < 99)
                        {
                            l_Needed = true;
                            break;
                        }
                    }

                    if (!l_Needed)
                        return;

                    // Retail floods the arena from all four gates at once; the old code sent a single
                    // brawler per kill, so 100 kills took hours. Keep one live brawler per gate and
                    // top the arena back up on every call (each brawler death calls this again).
                    std::list<Creature*> l_Brawlers;
                    GetCreatureListWithEntryInGrid(l_Brawlers, me, TanaanCreatures::NpcShatteredHandBrawler, 80.0f);

                    uint32 l_Alive = 0;
                    for (Creature* l_Brawler : l_Brawlers)
                    {
                        TempSummon* l_Summon = l_Brawler->ToTempSummon();
                        if (l_Brawler->isAlive() && l_Summon && l_Summon->GetSummonerGUID() == me->GetGUID())
                            ++l_Alive;
                    }

                    uint32 l_FirstGate = urand(0, 3);
                    for (uint32 l_Gate = 0; l_Alive < 4; ++l_Gate, ++l_Alive)
                    {
                        // Timed-or-dead: corpses and any stragglers left once everyone is done clear
                        // themselves instead of piling up forever (manual despawn was the old default).
                        if (Creature* l_Creature = me->SummonCreature(TanaanCreatures::NpcShatteredHandBrawler, g_ShatteredHandSpawn[(l_FirstGate + l_Gate) % 4], TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 3 * MINUTE * IN_MILLISECONDS))
                        {
                            // Must include PhaseBase alongside the event-specific bit: a bare
                            // overwrite to PhaseArenaOrcs alone shares no bit with Kargath's own
                            // phaseMask (1), so this brawler's own JustDied() could never find him
                            // again via FindNearestCreature() to continue the summon chain - the
                            // wave would stop dead after exactly one kill.
                            l_Creature->SetPhaseMask(TanaanPhases::PhaseBase | TanaanPhases::PhaseArenaOrcs, true);
                        }
                        else
                        {
                            TC_LOG_ERROR("scripts.tanaan", "[ KARGATH DEBUG ] SummonCreature FAILED");
                            break;
                        }
                    }
                }
            }
        };
};

/// 82057 - Shattered Hand Brawler
class npc_shattered_hand_brawler : public CreatureScript
{
    public:
        npc_shattered_hand_brawler() : CreatureScript("npc_shattered_hand_brawler") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_shattered_hand_brawlerAI(creature);
        }

        struct npc_shattered_hand_brawlerAI : public ScriptedAI
        {
            npc_shattered_hand_brawlerAI(Creature* creature) : ScriptedAI(creature) { }

            enum PosDefine
            {
                PosExtremeRight = 0,
                PosRight        = 1,
                PosLeft         = 2,
                PosExtremeLeft  = 3
            };

            uint64 m_TargetGuid = 0;

            void Reset() override
            {
                // The world DB also holds ~30 static brawler spawns standing in the gate windows. Only
                // Kargath's summons ever jump down (IsSummonedBy), so the static ones just stood there as
                // unreachable hostiles that players waited on or shot at. Keep them as crowd decoration.
                if (!me->ToTempSummon())
                {
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
                    me->SetReactState(REACT_PASSIVE);
                }
            }

            void JustDied(Unit* p_Killer) override
            {
                TC_LOG_ERROR("scripts.tanaan", "[KYH-001] BRAWLER_JUST_DIED guid=%u myPhase=%u pos=(%.1f,%.1f,%.1f)", me->GetGUIDLow(), me->GetPhaseMask(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());

                // Was TYPEID_PLAYER-only, so any brawler killed by a pet/guardian/totem
                // (Hunter pet, Warlock demon, Shaman totem, etc.) instead of the raw
                // player unit bailed out here silently - permanently stopping the wave
                // chain, since nothing else ever re-triggers Kargath's next summon.
                // Resolving through the owning player fixes that without affecting the
                // normal case (a player killer resolves to itself).
                Player* l_Player = p_Killer ? p_Killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;

                // Killed by something that isn't a player (arena prisoners, environment): credit the
                // player this brawler went for instead of dropping the kill.
                if (!l_Player && m_TargetGuid)
                    l_Player = Player::GetPlayer(*me, m_TargetGuid);

                // Refill the arena before any early-out below: a kill nobody could be credited for used
                // to return first and leave the arena permanently empty.
                if (Creature* l_Kargath = me->FindNearestCreature(TanaanCreatures::NpcKargath, 80.0f))
                {
                    if (l_Kargath->GetAI())
                        l_Kargath->AI()->DoAction(TanaanActions::ActionSummonHandBrawler);
                }
                else
                    TC_LOG_ERROR("scripts.tanaan", "[KYH-004c] KARGATH_NOT_FOUND within 80y of dead brawler (searcher phase=%u)", me->GetPhaseMask());

                if (!l_Player || l_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) != QUEST_STATUS_INCOMPLETE)
                    return;

                Position l_Pos;
                l_Player->GetPosition(&l_Pos);

                TC_LOG_ERROR("scripts.tanaan", "[KYH-001b] killerGuid=%u playerPhase=%u", l_Player->GetGUIDLow(), l_Player->GetPhaseMask());

                TC_LOG_ERROR("scripts.tanaan", "[KYH-ESCAPE] JustDied entry: guid=%u Add=%u InArena=%u",
                    l_Player->GetGUIDLow(), l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainAdd),
                    l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena));

                if (l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainAdd) <= 98 && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena) <= 98)
                {
                    if (l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena))
                        l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditCombattantSlainAdd, 1);

                    l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditCombattantSlainInArena, 1);
                }

                // Add >= 98, not == 98: if the escape scene was interrupted (death, relog, abandon and
                // re-accept) the first attempt already pushed Add to 99, and with == 98 it could never
                // start again - the player sat at 99/100 forever no matter how much they killed.
                if (l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainAdd) >= 98 && l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena) == 99)
                {
                    if (g_KillYourHundredPlayerScript)
                    {
                        uint32 l_SceneId = l_Player->PlayStandaloneScene(TanaanSceneObjects::SceneEscapingTheArena, 63, l_Pos);
                        g_KillYourHundredPlayerScript->m_PlayerSceneThirdInstanceId[l_Player->GetGUID()] = l_SceneId;
                        TC_LOG_ERROR("scripts.tanaan", "[KYH-ESCAPE] SceneEscapingTheArena started guid=%u sceneInstanceId=%u", l_Player->GetGUIDLow(), l_SceneId);
                    }

                    l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditCombattantSlainAdd, 1);
                }

                TC_LOG_ERROR("scripts.tanaan", "[KYH-ESCAPE] JustDied exit: guid=%u Add=%u InArena=%u",
                    l_Player->GetGUIDLow(), l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainAdd),
                    l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjCombattantSlainInArena));
            }

            void IsSummonedBy(Unit* p_Summoner) override
            {
                if (p_Summoner->ToCreature() && p_Summoner->GetEntry() == TanaanCreatures::NpcKargath)
                {
                    for (uint8 l_Itr = 0; l_Itr < 4; l_Itr++)
                    {
                        if (CheckPosition(me, g_ShatteredHandSpawn[l_Itr].m_positionX, g_ShatteredHandSpawn[l_Itr].m_positionY))
                        {
                            switch (l_Itr)
                            {
                                case PosDefine::PosExtremeRight:
                                    me->GetMotionMaster()->MoveJump(4419.021f, -2806.122f, 4.721f, 10.0f, 20.0f, 4.611885f, 1);
                                    break;
                                case PosDefine::PosRight:
                                    me->GetMotionMaster()->MoveJump(4407.139f, -2804.924f, 4.721f, 10.0f, 20.0f, 4.611885f, 1);
                                    break;
                                case PosDefine::PosLeft:
                                    me->GetMotionMaster()->MoveJump(4393.716f, -2804.005f, 4.612f, 10.0f, 20.0f, 4.611f, 1);
                                    break;
                                case PosDefine::PosExtremeLeft:
                                    me->GetMotionMaster()->MoveJump(4384.470f, -2799.359f, 4.281f, 10.0f, 20.0f, 4.611f, 1);
                                    break;
                                default:
                                    break;
                            }

                            break;
                        }
                    }
                }
            }

            void MovementInform(uint32 p_Type, uint32 /*p_Id*/) override
            {
                if (p_Type != EFFECT_MOTION_TYPE)
                    return;

                // Go for the nearest quester. The old version skipped anyone already in combat and
                // required them to be in front of the landing spot, which left every brawler after the
                // first standing idle once the fight had started.
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 80.0f);

                Player* l_Target = nullptr;
                for (Player* l_Player : l_PlayerList)
                {
                    if (!l_Player->isAlive() || l_Player->GetQuestStatus(TanaanQuests::QuestKillYourHundred) != QUEST_STATUS_INCOMPLETE)
                        continue;

                    if (!l_Target || me->GetDistance(l_Player) < me->GetDistance(l_Target))
                        l_Target = l_Player;
                }

                if (!l_Target)
                    return;

                m_TargetGuid = l_Target->GetGUID();
                uint64 l_Guid = m_TargetGuid;
                AddTimedDelayedOperation(50, [this, l_Guid]() -> void
                {
                    if (Player* l_Player = Player::GetPlayer(*me, l_Guid))
                        AttackStart(l_Player);
                });
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                UpdateOperations(p_Diff);

                if (!UpdateVictim())
                    return;

                DoMeleeAttackIfReady();
            }
        };
};

/// Archmage Khadgar - 78561 (Main quest giver/taker)
class npc_archmage_khadgar_shadowmoon : public CreatureScript
{
    public:
        npc_archmage_khadgar_shadowmoon() : CreatureScript("npc_archmage_khadgar_shadowmoon")
        {
        }

        bool OnQuestReward(Player* p_Player, Creature* p_Creature, const Quest* p_Quest, uint32 /*p_Option*/) override
        {
            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestKillYourHundred:
                {

                    if (p_Creature->GetAI())
                    {
                        p_Creature->AI()->SetData(0, 1500);
                        p_Creature->AI()->SetGUID(p_Player->GetGUID(), 0);
                    }
                    break;
                }
                default:
                    break;
            }

            // Nothing here force-adds a follow-up quest, so return false (was
            // unconditionally true) to let the client auto-offer whatever quest is
            // next from this NPC instead of requiring a manual re-click.
            return false;
        }

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_archmage_khadgar_shadowmoonAI(creature);
        }

        struct npc_archmage_khadgar_shadowmoonAI : public ScriptedAI
        {
            npc_archmage_khadgar_shadowmoonAI(Creature* creature) : ScriptedAI(creature) { }

            uint16 m_SceneTimer;
            uint64 p_PlayerGuid;

            void Reset() override
            {
                p_PlayerGuid = 0;
                m_SceneTimer = 0;
            }

            void SetData(uint32 /*p_Id*/, uint32 p_Value) override
            {
                m_SceneTimer = (uint16)p_Value;
            }

            void SetGUID(uint64 p_Guid, int32 /*p_Id*/) override
            {
                p_PlayerGuid = p_Guid;
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (m_SceneTimer)
                {
                    if (m_SceneTimer <= m_SceneTimer)
                    {
                        if (p_PlayerGuid)
                        {
                            if (Player* l_Player = me->GetPlayer(*me, p_PlayerGuid))
                            {
                                {
                                    uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                                    l_RevertPhaseMask |= (TanaanPhases::PhaseYrelQuestGiver);
                                    l_RevertPhaseMask &= ~(TanaanPhases::PhaseOlinLiadrin);
                                    l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                                }

                                l_Player->PlayScene(TanaanSceneObjects::SceneLiadrinAndOlinEnter, l_Player);
                            }
                        }
                        m_SceneTimer = 0;
                    }
                    else
                        m_SceneTimer -= p_Diff;
                }
            }
        };
};

/// Masters of Shadow bosses (Ungra, Gurran, Ankova) are single shared spawns. With the default 2-5 min
/// corpse + respawn timers, anyone arriving right after another player's kill found nothing and had to
/// wait (abandoning the quest doesn't bring them back). Keep the corpse briefly for looting, then respawn.
static void TanaanMastersOfShadowFastRespawn(Creature* p_Creature)
{
    p_Creature->SetCorpseDelay(15);
    p_Creature->SetRespawnDelay(5);
}

/// 79583 - Ungra
class npc_tanaan_ungra : public CreatureScript
{
    public:
        npc_tanaan_ungra() : CreatureScript("npc_tanaan_ungra")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_ungraAI(creature);
        }

        struct npc_tanaan_ungraAI : public ScriptedAI
        {
            npc_tanaan_ungraAI(Creature* creature) : ScriptedAI(creature) { }

            void Reset() override
            {
                TanaanMastersOfShadowFastRespawn(me);
            }

            void JustDied(Unit* /*p_Killer*/) override
            {
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 20.0f);

                for (Player* l_Player : l_PlayerList)
                {
                    if (!l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjUngraMastersOfShadowAlly) && !l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjUngraMastersOfShadowHorde))
                        l_Player->KilledMonsterCredit(me->GetEntry());
                }
            }
        };
};

/// 79585 - Taskmaster Gurran
class npc_taskmaster_gurran : public CreatureScript
{
    public:
        npc_taskmaster_gurran() : CreatureScript("npc_taskmaster_gurran")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_taskmaster_gurranAI(creature);
        }

        struct npc_taskmaster_gurranAI : public ScriptedAI
        {
            npc_taskmaster_gurranAI(Creature* creature) : ScriptedAI(creature) { }

            void Reset() override
            {
                TanaanMastersOfShadowFastRespawn(me);
            }

            void JustDied(Unit* /*p_Killer*/) override
            {
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 20.0f);

                for (Player* l_Player : l_PlayerList)
                {
                    if (!l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjGurranMastersOfShadowAlly) && !l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjGurranMastersOfShadowHorde))
                        l_Player->KilledMonsterCredit(me->GetEntry());
                }
            }
        };
};

/// 79593 - Ankova the Fallen
class npc_ankova_the_fallen : public CreatureScript
{
    public:
        npc_ankova_the_fallen() : CreatureScript("npc_ankova_the_fallen")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_ankova_the_fallenAI(creature);
        }

        struct npc_ankova_the_fallenAI : public ScriptedAI
        {
            npc_ankova_the_fallenAI(Creature* creature) : ScriptedAI(creature) { }

            void Reset() override
            {
                TanaanMastersOfShadowFastRespawn(me);
            }

            void JustDied(Unit* /*p_Killer*/) override
            {
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 20.0f);

                for (Player* l_Player : l_PlayerList)
                {
                    if (!l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjAnkovaMastersOfShadowsAlly) && !l_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjAnkovaMastersOfShadowsHorde))
                        l_Player->KilledMonsterCredit(me->GetEntry());
                }
            }
        };
};

/// 79794 - Yrel
class npc_tanaan_yrel : public CreatureScript
{
    public:
        npc_tanaan_yrel() : CreatureScript("npc_tanaan_yrel")
        {
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestYrelTanaan || p_Quest->GetQuestId() == TanaanQuests::QuestYrelHorde)
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhaseYrelQuestGiver);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                Position l_Pos;
                p_Creature->GetPosition(&l_Pos);

                p_Player->SummonCreature(TanaanCreatures::NpcYrel, l_Pos);

                // The PhaseYrelQuestGiver removal above was already the
                // intended hide mechanism, but this spawn's static phaseMask
                // is 65535 (visible in all phases), so removing one bit from
                // the player never actually hid it. Permanent since the
                // ender is the summoned 78994, not this static instance.
                p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                p_Creature->DestroyForPlayer(p_Player);

                if (g_TanaanHideRestorePlayerScript)
                    g_TanaanHideRestorePlayerScript->m_YrelGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
            }

            return false;
        }
};

/// 78994 - Yrel
class npc_tanaan_yrel_summon : public CreatureScript
{
    public:
        npc_tanaan_yrel_summon() : CreatureScript("npc_tanaan_yrel_summon")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_yrel_summonAI(creature);
        }

        struct npc_tanaan_yrel_summonAI : public ScriptedAI
        {
            npc_tanaan_yrel_summonAI(Creature* creature) : ScriptedAI(creature)
            {
                m_IsSummoned = false;
                m_PlayerGuid = 0;
            }

            enum eEvents
            {
                EventCheckStopFollow = 1,
                EventContinueRun     = 2
            };

            bool m_IsSummoned;
            EventMap m_Events;
            uint64 m_PlayerGuid;
            // Set once the escort has reached Maladaar and switched to the
            // fixed waypoint walk (MovePoint chain in MovementInform) - the
            // resume-follow check in UpdateAI must stop once this is true,
            // otherwise it would fight the waypoint movement.
            bool m_ReachedMaladaar;

            void Reset() override
            {
                me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                m_ReachedMaladaar = false;
            }

			void IsSummonedBy(Unit* p_Summoner) override
			{
				m_IsSummoned = true;

				me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
				m_PlayerGuid = p_Summoner->GetGUID();

				// Yrel is meant to just run alongside the player for the whole
				// escort - nearby hostile mobs pulling her into combat
				// interrupted the FOLLOW motion generator and nothing reliably
				// recovered from that. Immune + passive from the start prevents
				// her from ever being engaged in the first place.
				me->SetReactState(REACT_PASSIVE);
				me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
				me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);

				me->GetMotionMaster()->MoveFollow(p_Summoner, 1.0f, 1.0f);

				m_Events.ScheduleEvent(eEvents::EventCheckStopFollow, 6000);
			}

            void MovementInform(uint32 /*p_Type*/, uint32 p_Id) override
            {
                switch (p_Id)
                {
                    case 1:
                        me->GetMotionMaster()->MovePoint(2, 4540.006f, -2501.200f, 20.08f);
                        break;
                    case 2:
                        me->GetMotionMaster()->MovePoint(3, 4541.180f, -2474.347f, 25.218f);
                        break;
                    case 3:
                        me->GetMotionMaster()->MovePoint(4, 4513.743f, -2473.987f, 25.298f);
                        break;
                    case 4:
                        me->GetMotionMaster()->MovePoint(5, 4516.58f, -2495.62f, 25.872f);
                        break;
                    case 5:
                    {
                        if (m_PlayerGuid)
                        {
                            if (Player* l_Player = me->GetPlayer(*me, m_PlayerGuid))
                            {
                                {
                                    uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                                    l_RevertPhaseMask |= (TanaanPhases::PhaseYrelQuestTaker);
                                    l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                                }

                                if (l_Player->HasQuest(TanaanQuests::QuestYrelTanaan) || l_Player->HasQuest(TanaanQuests::QuestYrelHorde))
                                    l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEscortYrel, 1);

                                me->DespawnOrUnsummon();
                            }
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (m_IsSummoned)
                {
                    m_Events.Update(p_Diff);

                    switch (m_Events.ExecuteEvent())
                    {
                        case eEvents::EventCheckStopFollow:
                        {
                            if (Creature* l_BaseCheck = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcExarchMaladaar, 50.0f))
                            {
                                me->GetMotionMaster()->Clear();
                                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);

                                if (me->HasUnitState(UNIT_STATE_FOLLOW))
                                    me->ClearUnitState(UNIT_STATE_FOLLOW);

                                m_ReachedMaladaar = true;
                                m_Events.CancelEvent(eEvents::EventCheckStopFollow);
                                m_Events.ScheduleEvent(eEvents::EventContinueRun, 1000);
                            }
                            else
                                m_Events.ScheduleEvent(eEvents::EventCheckStopFollow, 800);

                            break;
                        }
                        case eEvents::EventContinueRun:
                        {
                            me->GetMotionMaster()->MovePoint(1, 4539.223f, -2521.753f, 14.361f);
                            break;
                        }
                        default:
                            break;
                    }

                    // A hostile mob attacking Yrel or the escorted player
                    // interrupts the FOLLOW motion generator (combat
                    // movement takes over) and nothing resumed it afterward,
                    // leaving Yrel stuck wherever the fight ended - same bug
                    // already fixed for the Cordana/Liadrin escorts. Only
                    // applies before the waypoint-walk phase starts.
                    if (!m_ReachedMaladaar && !me->isInCombat() &&
                        me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    {
                        if (Player* l_Player = me->GetPlayer(*me, m_PlayerGuid))
                        {
                            me->GetMotionMaster()->Clear();
                            me->GetMotionMaster()->MoveFollow(l_Player, 1.0f, 1.0f);
                        }
                    }
                }
            }
        };
};

/// 79537 - Exarch Maladaar
class npc_exarch_maladaar_tanaan_cave : public CreatureScript
{
    public:
        npc_exarch_maladaar_tanaan_cave() : CreatureScript("npc_exarch_maladaar_tanaan_cave")
        {
        }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_exarch_maladaar_tanaan_caveAI(p_Creature);
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerAlly)
            {
                if (p_Creature->GetAI())
                {
                    p_Creature->AI()->SetGUID(p_Player->GetGUID(), 0);
//                    p_Creature->AI()->DoAction(1);
                }
            }

            return false;
        }

        struct npc_exarch_maladaar_tanaan_caveAI : public ScriptedAI
        {
            npc_exarch_maladaar_tanaan_caveAI(Creature* p_Creature) : ScriptedAI(p_Creature)
            {
                m_PlayerGuid = 0;
            }

            uint64 m_PlayerGuid;

            void SetGUID(uint64 p_Guid, int32 /*p_Id*/) override
            {
                m_PlayerGuid = p_Guid;
            }

            void DoAction(int32 const /*p_Id*/) override
            {
                Talk(0);

                if (m_PlayerGuid)
                {
                    if (GameObject* l_Gob = GetClosestGameObjectWithEntry(me, TanaanGameObjects::GobIronCageDoor, 80.0f))
                    {
                        if (Player* l_Player = me->GetPlayer(*me, m_PlayerGuid))
                            l_Gob->UseDoorOrButton(120000, false, l_Player);
                    }
                }
            }
        };
};

/// 79702 - Keli'Dan the Breaker
class npc_keli_dan_the_breaker : public CreatureScript
{
    public:
        npc_keli_dan_the_breaker() : CreatureScript("npc_keli_dan_the_breaker")
        {
        }

        CreatureAI* GetAI(Creature* p_Creature) const
        {
            return new npc_keli_dan_the_breakerAI(p_Creature);
        }

        struct npc_keli_dan_the_breakerAI : public ScriptedAI
        {
            npc_keli_dan_the_breakerAI(Creature* p_Creature) : ScriptedAI(p_Creature) { }

            void EnterCombat(Unit* /*p_Victim*/) override
            {
                if (GameObject* l_Gob = GetClosestGameObjectWithEntry(me, TanaanGameObjects::GobIronCageDoor, 40.0f))
                {
                    l_Gob->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
                    l_Gob->SetGoState(GO_STATE_READY);
                }
            }

            void JustDied(Unit* /*p_Killer*/) override
            {
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 36.0f);

                for (Player* l_Player : l_PlayerList)
                {
                    if (l_Player->HasQuest(TanaanQuests::QuestKeliDanTheBreakerAlly) || l_Player->HasQuest(TanaanQuests::QuestKeliDanTheBreakerHorde))
                    {
                        Position l_Pos;

                        l_Player->GetPosition(&l_Pos);
                        l_Player->KilledMonsterCredit(me->GetEntry());
                        g_CavernTeleportPlayerScript->m_PlayerSceneFirstInstanceId[l_Player->GetGUID()] = l_Player->PlayStandaloneScene(TanaanSceneObjects::SceneNerZhulReveal, 16, l_Pos);
                    }
                }
            }
        };
};

/// 78430 - Cordana Felsong
class npc_cordana_felsong_blackrock : public CreatureScript
{
    public:
        npc_cordana_felsong_blackrock() : CreatureScript("npc_cordana_felsong_blackrock")
        {
        }

        // Without an explicit OnGossipHello, a ScriptName'd creature in this
        // core never shows its quest menu at all - the automatic
        // default-quest-giver fallback only applies to unscripted NPCs.
        // Static Cordana at Blackrock Quarry (guid 1384388) had a
        // ScriptName but no gossip handler, so clicking her did nothing.
        bool OnGossipHello(Player* p_Player, Creature* p_Creature) override
        {
            p_Player->PrepareQuestMenu(p_Creature->GetGUID());
            p_Player->SEND_GOSSIP_MENU(1, p_Creature->GetGUID());

            return true;
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestTheBattleOfTheForge)
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhaseLiadrinCordana);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                p_Player->PlayScene(TanaanSceneObjects::SceneBlackHandReveal, p_Player);

                // Summon at the player's own live position (not a fixed
                // coordinate) so the escort companion starts right next to
                // them and immediately follows - a fixed spawn point far
                // from the player left the static Cordana/Liadrin visible
                // together with the (distant, not-yet-following) summoned
                // ones, looking like duplicates.
                Position l_SummonPos;
                p_Player->GetPosition(&l_SummonPos);
                p_Player->SummonCreature(TanaanCreatures::NpcLadyLiadrin, l_SummonPos);
                p_Player->SummonCreature(TanaanCreatures::NpcCordanaFelsong, l_SummonPos);

                // Hide this static Cordana permanently for this player -
                // safe since the quest ends at a different NPC (78996).
                // Restored on abandon - see playerScript_tanaan_hide_restore.
                if (p_Creature)
                {
                    p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                    p_Creature->DestroyForPlayer(p_Player);

                    if (g_TanaanHideRestorePlayerScript)
                        g_TanaanHideRestorePlayerScript->m_BattleOfTheForgeGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
                }
            }

            return false;
        }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_cordana_felsong_blackrockAI(p_Creature);
        }

        struct npc_cordana_felsong_blackrockAI : public ScriptedAI
        {
            npc_cordana_felsong_blackrockAI(Creature* p_Creature) : ScriptedAI(p_Creature)
            {
                m_PlayerGuid = 0;
                m_Summoned = false;
            }

            uint64 m_PlayerGuid;
            bool m_Summoned;

            void IsSummonedBy(Unit* p_Summoner) override
            {
                m_Summoned = true;

                if (p_Summoner->GetTypeId() != TYPEID_PLAYER)
                    return;

				me->AddAura(TanaanSpells::SpellCoverOfElune, me);

                m_PlayerGuid = p_Summoner->GetGUID();

                if (Player* l_Player = p_Summoner->ToPlayer())
                    me->GetMotionMaster()->MoveFollow(l_Player, 0.2f, 0.3f);
            }

            void UpdateAI(const uint32 /*diff*/) override
            {
                if (!m_Summoned)
                    return;

                if (Player* l_EscortedPlayer = sObjectAccessor->FindPlayer(m_PlayerGuid))
                {
                    if (Unit* l_Target = l_EscortedPlayer->getVictim())
                    {
                        if (!me->IsWithinMeleeRange(l_Target))
                        {
                            Position l_Pos;
                            l_EscortedPlayer->GetPosition(&l_Pos);

                            me->GetMotionMaster()->MoveCharge(l_Pos.m_positionX, l_Pos.m_positionY, l_Pos.m_positionZ, me->GetSpeed(MOVE_RUN));
                            return;
                        }

                        me->Attack(l_Target, true);
                        DoMeleeAttackIfReady();
                        return;
                    }

                    // Resume escorting once combat ends - without this the MotionMaster
                    // is left wherever the last MoveCharge/attack left it and Cordana
                    // never follows again after fighting.
                    if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    {
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveFollow(l_EscortedPlayer, 0.2f, 0.3f);
                    }

                    if ((l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_COMPLETE ||
                         l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_REWARDED ||
                         l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_NONE))
                        me->DespawnOrUnsummon();
                }
            }
        };
};

/// 78430 - Lady Liadrin
class npc_lady_liadrin_blackrock : public CreatureScript
{
    public:
        npc_lady_liadrin_blackrock() : CreatureScript("npc_lady_liadrin_blackrock")
        {
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestKeliDanTheBreakerHorde)
            {
                if (p_Creature->GetAI())
                {
///                    p_Creature->AI()->DoAction(1);
                }
            }

            return false;
        }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_lady_liadrin_blackrockAI(p_Creature);
        }

        struct npc_lady_liadrin_blackrockAI : public ScriptedAI
        {
            npc_lady_liadrin_blackrockAI(Creature* p_Creature) : ScriptedAI(p_Creature)
            {
                m_PlayerGuid = 0;
                m_Summoned = false;
            }

            uint64 m_PlayerGuid;
            bool m_Summoned;
            void DoAction(int32 const /*p_Id*/) override
            {
                /// TALK
                Talk(0);

                if (GameObject* l_Gob = GetClosestGameObjectWithEntry(me, TanaanGameObjects::GobIronCageDoor, 80.0f))
                    l_Gob->UseDoorOrButton(120000, false);
            }

            void IsSummonedBy(Unit* p_Summoner) override
            {
                m_Summoned = true;

                if (p_Summoner->GetTypeId() != TYPEID_PLAYER)
                    return;

                m_PlayerGuid = p_Summoner->GetGUID();

                if (Player* l_Player = p_Summoner->ToPlayer())
                    me->GetMotionMaster()->MoveFollow(l_Player, 0.2f, 5.7f);
            }

            void UpdateAI(const uint32 /*diff*/) override
            {
                if (!m_Summoned)
                    return;

                if (Player* l_EscortedPlayer = sObjectAccessor->FindPlayer(m_PlayerGuid))
                {
                    if (Unit* l_Target = l_EscortedPlayer->getVictim())
                    {
                        if (!me->IsWithinMeleeRange(l_Target))
                        {
                            Position l_Pos;
                            l_EscortedPlayer->GetPosition(&l_Pos);

                            me->GetMotionMaster()->MoveCharge(l_Pos.m_positionX, l_Pos.m_positionY, l_Pos.m_positionZ, me->GetSpeed(MOVE_RUN));
                            return;
                        }

                        me->Attack(l_Target, true);
                        DoMeleeAttackIfReady();
                        return;
                    }

                    // Resume escorting once combat ends - without this the MotionMaster
                    // is left wherever the last MoveCharge/attack left it and Liadrin
                    // never follows again after fighting.
                    if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    {
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveFollow(l_EscortedPlayer, 0.2f, 5.7f);
                    }

                    if ((l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_COMPLETE ||
                        l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_REWARDED ||
                        l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_NONE))
                        me->DespawnOrUnsummon();
                }
            }
        };
};

/// 80786 - Blackrock Grunt
class npc_blackrock_grunt : public CreatureScript
{
    public:
        npc_blackrock_grunt() : CreatureScript("npc_blackrock_grunt")
        {
        }

        CreatureAI* GetAI(Creature* p_Creature) const
        {
            return new npc_lady_liadrin_blackrockAI(p_Creature);
        }

        struct npc_lady_liadrin_blackrockAI : public ScriptedAI
        {
            npc_lady_liadrin_blackrockAI(Creature* p_Creature) : ScriptedAI(p_Creature) { }

            void JustDied(Unit* /*p_Killer*/) override
            {
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 3.0f);

                for (Player* l_Player : l_PlayerList)
                {
                    if (l_Player->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_INCOMPLETE)
                        l_Player->KilledMonsterCredit(TanaanKillCredits::CreditBlackrockGrunt);
                }
            }
        };
};

/// 80775/81294 - Ogron Warcrusher
class npc_ogron_warcrusher : public CreatureScript
{
    public:
        npc_ogron_warcrusher() : CreatureScript("npc_ogron_warcrusher")
        {
        }

        CreatureAI* GetAI(Creature* p_Creature) const
        {
            return new npc_ogron_warcrusherAI(p_Creature);
        }

        struct npc_ogron_warcrusherAI : public ScriptedAI
        {
            npc_ogron_warcrusherAI(Creature* p_Creature) : ScriptedAI(p_Creature) { }

            EventMap m_Events;

            enum eEvents
            {
                EventAddaura = 1
            };

            void Reset() override
            {
                m_Events.Reset();
                m_Events.ScheduleEvent(EventAddaura, 3000);
            }

            void JustDied(Unit* /*p_Killer*/) override
            {
                std::list<Player*> l_PlayerList;
                GetPlayerListInGrid(l_PlayerList, me, 3.0f);

                for (Player* l_Player : l_PlayerList)
                {
                    if (l_Player->GetQuestStatus(TanaanQuests::QuestTheBattleOfTheForge) == QUEST_STATUS_INCOMPLETE)
                        l_Player->KilledMonsterCredit(TanaanKillCredits::CreditOgronWarcrusher);
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                m_Events.Update(p_Diff);

                switch (m_Events.ExecuteEvent())
                {
                    case eEvents::EventAddaura:
                        me->AddAura(TanaanSpells::SpellCrushingStomp, me);
                        m_Events.ScheduleEvent(eEvents::EventAddaura, 12000);
                        break;
                }
            }
        };
};

/// 78996 - Farseer Drek'Thar
class npc_farseer_drek_thar : public CreatureScript
{
    public:
        npc_farseer_drek_thar() : CreatureScript("npc_farseer_drek_thar")
        {
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, Quest const* p_Quest) override
        {
            uint64 l_PlayerPhase = p_Player->GetPhaseMask();

            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestGaNarOfTheFrostwolf:
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseThaelinQuestGiver | TanaanPhases::PhaseCannonTurret);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                    p_Player->PlayScene(TanaanSceneObjects::SceneWaterPortal, p_Player);
                }
                    break;
                default:
                    break;
            }
            return true;
        }

        bool OnQuestReward(Player* p_Player, Creature* /*p_Creature*/, const Quest* p_Quest, uint32 /*p_Option*/) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestTheBattleOfTheForge && g_MapShiftPlayerScript)
            {
                Position l_Pos;

                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhasePoolMobs | TanaanPhases::PhaseGroupPool);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
                p_Player->GetPosition(&l_Pos);

                g_MapShiftPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneDamExplosion, 16, l_Pos);

            }

            return false;
        }
};

/// 78568 - Thaelin Darkanvil
class npc_thaelin_darkanvil_tanaan : public CreatureScript
{
    public:
        npc_thaelin_darkanvil_tanaan() : CreatureScript("npc_thaelin_darkanvil_tanaan")
        {
        }

        bool OnGossipHello(Player* p_Player, Creature* p_Creature) override
        {
            TC_LOG_ERROR("scripts.tanaan", "[ THAELIN DEBUG ] OnGossipHello fired guid=%u playerGuid=%u npcflag=%u phase=%u playerPhase=%u dist=%.1f",
                p_Creature->GetGUIDLow(), p_Player->GetGUIDLow(), p_Creature->GetUInt32Value(UNIT_FIELD_NPC_FLAGS),
                p_Creature->GetPhaseMask(), p_Player->GetPhaseMask(), p_Creature->GetDistance(p_Player));

            if (const Quest* l_Quest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestTakingATripToTheTopOfTheTank))
                p_Player->PlayerTalkClass->SendQuestQueryResponse(l_Quest);

            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Yes, I need you to help me operate that enormous tank.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_VENDOR, "I would like to buy from you.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRADE);
            p_Player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "I would like to check your quests, please.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
            p_Player->SEND_GOSSIP_MENU(1, p_Creature->GetGUID());

            TC_LOG_ERROR("scripts.tanaan", "[ THAELIN DEBUG ] OnGossipHello sent gossip menu to guid=%u", p_Player->GetGUIDLow());

            return true;
        }

        bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 /*sender*/, uint32 p_Action) override
        {
            p_Player->PlayerTalkClass->ClearMenus();

            if (p_Action == GOSSIP_ACTION_INFO_DEF + 1)
            {
                if (p_Player->GetQuestStatus(TanaanQuests::QuestTakingATripToTheTopOfTheTank) != QUEST_STATUS_INCOMPLETE/* && p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjTopOfTheTank) >= 1*/)
                {
                    p_Player->CLOSE_GOSSIP_MENU();
                    return true;
                }

                Position l_Pos;
                p_Creature->GetPosition(&l_Pos);
                p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditSpeakWithThaelin, 1);
                p_Player->CLOSE_GOSSIP_MENU();

                if (Creature* l_Thaelin = p_Player->SummonCreature(p_Creature->GetEntry(), l_Pos))
                {
                    l_Thaelin->SetPhaseMask(4294967295, true);
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseThaelinQuestGiver);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                }
            }
            else if (p_Action == GOSSIP_ACTION_TRADE)
                p_Player->GetSession()->SendListInventory(p_Creature->GetGUID());
            else if (p_Action == GOSSIP_ACTION_INFO_DEF + 2)
            {
                const Quest* l_TasteQuest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestATasteOfIron);
                const Quest* l_ShadowQuest = sObjectMgr->GetQuestTemplate(TanaanQuests::QuestShadowOfTheWorldbreaker);

                if (l_TasteQuest && l_ShadowQuest)
                {
                    if (p_Player->GetQuestStatus(TanaanQuests::QuestShadowOfTheWorldbreaker) != QUEST_STATUS_REWARDED)
                        p_Player->PlayerTalkClass->SendQuestGiverQuestDetails(l_ShadowQuest, p_Creature->GetGUID());

                    if (p_Player->GetQuestStatus(TanaanQuests::QuestTakingATripToTheTopOfTheTank) == QUEST_STATUS_REWARDED)
                        p_Player->PlayerTalkClass->SendQuestGiverQuestDetails(l_TasteQuest, p_Creature->GetGUID());
                }
            }


            return true;
        }

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_thaelin_darkanvil_tanaanAI(creature);
        }

        struct npc_thaelin_darkanvil_tanaanAI : public ScriptedAI
        {
            npc_thaelin_darkanvil_tanaanAI(Creature* creature) : ScriptedAI(creature)
            {
                m_PlayerGuid = 0;
            }

            enum eEvents
            {
                EventCheckTalk = 1
            };

            EventMap m_Events;
            uint64 m_PlayerGuid;
            bool m_Summoned;

            void Reset() override
            {
                m_Summoned = false;
                m_Events.Reset();

                if (GameObject* l_MakeshiftPlunger = GetClosestGameObjectWithEntry(me, 231066, 10.0f))
                    me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            }

            void IsSummonedBy(Unit* p_Summoner) override
            {
                m_Summoned = true;
                m_PlayerGuid = p_Summoner->GetGUID();
                me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_VENDOR);
                me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);

                /// TALK
                Talk(0);

                if (Player* l_Player = p_Summoner->ToPlayer())
                    me->GetMotionMaster()->MoveFollow(l_Player, 0, 1.0f);

                m_Events.ScheduleEvent(eEvents::EventCheckTalk, 5000);
            }

            void DamageTaken(Unit* /*p_Attacker*/, uint32& p_Damage, const SpellInfo* /*l_Spellinfo*/) override
            {
                if (p_Damage >= me->GetHealth())
                    me->SetFullHealth();
            }

            void MovementInform(uint32 p_Type, uint32 /*p_Id*/) override
            {
                if (p_Type == FOLLOW_MOTION_TYPE)
                {
                    if (Creature* l_Thaelin = GetClosestCreatureWithEntry(me, TanaanCreatures::NpcThaelinDarkanvil, 4.0f))
                    {
                        /// TALK
                        Talk(3);
                        Position l_Pos;
                        l_Thaelin->GetPosition(&l_Pos);

                        me->GetMotionMaster()->Clear();


                        if (m_PlayerGuid)
                        {
                            if (Player* l_Player = me->GetPlayer(*me, m_PlayerGuid))
                            {
                                l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEscortThaelin, 1);

                                {
                                    uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                                    l_RevertPhaseMask |= (TanaanPhases::PhaseThaelinTurret);
                                    l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                                }
                                me->DespawnOrUnsummon();
                            }
                        }
                    }
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                m_Events.Update(p_Diff);

                if (!m_Summoned)
                    return;

                switch (m_Events.ExecuteEvent())
                {
                    case eEvents::EventCheckTalk:
                        if (GetClosestCreatureWithEntry(me, TanaanCreatures::NpcGogluk, 85.0f))
                            Talk(1); ///< TALK
                        else
                            m_Events.ScheduleEvent(eEvents::EventCheckTalk, 800);
                        break;
                    default:
                        break;
                }

                if (!m_PlayerGuid)
                    return;

                if (Player* l_EscortedPlayer = sObjectAccessor->FindPlayer(m_PlayerGuid))
                {
                    if (Unit* l_Target = l_EscortedPlayer->getVictim())
                    {
                        if (!me->IsWithinMeleeRange(l_Target))
                        {
                            Position l_Pos;
                            l_EscortedPlayer->GetPosition(&l_Pos);

                            me->GetMotionMaster()->MoveCharge(l_Pos.m_positionX, l_Pos.m_positionY, l_Pos.m_positionZ, me->GetSpeed(MOVE_RUN));
                            return;
                        }

                        me->Attack(l_Target, true);
                        DoMeleeAttackIfReady();
                        return;
                    }

                    // No current victim - either never fought, or just finished a
                    // MoveCharge/melee interruption above. Without this, once the
                    // player's victim goes back to null the MotionMaster is left
                    // wherever the charge/attack left it (idle) and Thaelin never
                    // resumes escorting - he just stands there after every fight.
                    if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    {
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveFollow(l_EscortedPlayer, 0, 1.0f);
                    }

                    if ((l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTakingATripToTheTopOfTheTank) == QUEST_STATUS_COMPLETE ||
                         l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTakingATripToTheTopOfTheTank) == QUEST_STATUS_REWARDED ||
                         l_EscortedPlayer->GetQuestStatus(TanaanQuests::QuestTakingATripToTheTopOfTheTank) == QUEST_STATUS_NONE))
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }
                }
            }
        };
};

/// 86039 - Gogluk
class npc_tanaan_gogluk : public CreatureScript
{
    public:
        npc_tanaan_gogluk() : CreatureScript("npc_tanaan_gogluk")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_goglukAI(creature);
        }

        struct npc_tanaan_goglukAI : public ScriptedAI
        {
            npc_tanaan_goglukAI(Creature* creature) : ScriptedAI(creature) { }

            void Reset() override
            {
                Position l_Pos;
                me->GetPosition(&l_Pos);
            }

            void SetPassengersFightingOrDespawn(uint8 p_Seat, bool p_Despawn, Vehicle* p_Vehicle, Unit* p_Target = nullptr)
            {
                if (Unit* l_Passenger = p_Vehicle->GetPassenger(p_Seat))
                {
                    if (Creature* l_Creature = l_Passenger->ToCreature())
                    {
                        if (l_Creature->GetAI())
                        {
                            if (!p_Despawn)
                            {
                                l_Creature->SetInCombatWith(p_Target);
                                l_Creature->AI()->DoAction(1);
                            }
                            else
                                l_Creature->DespawnOrUnsummon();
                        }
                    }
                }
            }

            void EnterCombat(Unit* p_Attacker) override
            {
                if (me->IsVehicle())
                {
                    if (Vehicle* l_Vehicle = me->GetVehicleKit())
                    {
                        SetPassengersFightingOrDespawn(0, false, l_Vehicle, p_Attacker);
                        SetPassengersFightingOrDespawn(1, false, l_Vehicle, p_Attacker);
                    }
                }
            }

            void JustDied(Unit* /*p_Killer*/) override
            {
                if (me->IsVehicle())
                {
                    if (Vehicle* l_Vehicle = me->GetVehicleKit())
                    {
                        SetPassengersFightingOrDespawn(0, true, l_Vehicle);
                        SetPassengersFightingOrDespawn(1, true, l_Vehicle);
                    }
                }
            }

            void EnterEvadeMode() override
            {
                if (me->IsVehicle())
                {
                    if (Vehicle* l_Vehicle = me->GetVehicle())
                    {
                        if (Unit* l_Passenger = l_Vehicle->GetPassenger(0))
                            l_Passenger->CombatStop(true);

                        if (Unit* l_Passenger = l_Vehicle->GetPassenger(1))
                            l_Passenger->CombatStop(true);
                    }
                }
            }
        };
};

/// 86690/86691 - Gogluk Adds
class npc_tanaan_gogluk_adds : public CreatureScript
{
    public:
        npc_tanaan_gogluk_adds() : CreatureScript("npc_tanaan_gogluk_adds")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_gogluk_addsAI(creature);
        }

        struct npc_tanaan_gogluk_addsAI : public ScriptedAI
        {
            npc_tanaan_gogluk_addsAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eEvents
            {
                EventCannonBarrage = 1,
                EventMachineGun    = 2
            };

            void DoAction(int32 const /*p_Action*/) override
            {
                switch (me->GetEntry())
                {
                    case TanaanCreatures::NpcCannonTurret:
                        m_Events.ScheduleEvent(eEvents::EventCannonBarrage, 1000);
                        break;
                    case TanaanCreatures::NpcGunTurret:
                        m_Events.ScheduleEvent(eEvents::EventMachineGun, 3000);
                        break;
                    default:
                        break;
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                m_Events.Update(p_Diff);

                switch (m_Events.ExecuteEvent())
                {
                    case eEvents::EventCannonBarrage:
                        if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                            me->CastSpell(l_Target, TanaanSpells::SpellCannonBarrage, false);
                        m_Events.ScheduleEvent(eEvents::EventCannonBarrage, 80000);
                        break;
                    case eEvents::EventMachineGun:
                        if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                            me->CastSpell(l_Target, TanaanSpells::SpellMachineGun, true);
                        m_Events.ScheduleEvent(eEvents::EventMachineGun, 8000);
                        break;
                    default:
                        break;
                }
            }
        };
};

/// 80521 - Thaelin Darkanvil
class npc_thaelin_tanaan_questgiver : public CreatureScript
{
    public:
        npc_thaelin_tanaan_questgiver() : CreatureScript("npc_thaelin_tanaan_questgiver")
        {
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchAlly || p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchHorde)
            {
                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (g_TheHomeStretchPlayerScript)
                    g_TheHomeStretchPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneFinaleIronBastion, 16, l_Pos);

                if (p_Creature->GetAI())
                    p_Creature->GetAI()->SetGUID(p_Player->GetGUID());
            }

            return false;
        }

        bool OnQuestReward(Player* /*p_Player*/, Creature* p_Creature, const Quest* p_Quest, uint32 /*p_Option*/) override
        {
            // Was `return true` for every quest turned in here except this one
            // specific quest ID, silently suppressing the client's normal
            // "auto-offer the next available quest" behavior for anything else this
            // NPC hands out. Nothing else here force-adds a follow-up quest, so
            // false is correct for the unhandled case.
            if (p_Quest->GetQuestId() != TanaanQuests::QuestTakingATripToTheTopOfTheTank)
                return false;

            std::list<Creature*> l_ThaelinList;
            p_Creature->GetCreatureListWithEntryInGrid(l_ThaelinList, TanaanCreatures::NpcThaelinDarkanvilSecond, 15.0f);

            for (Creature* l_Thaelin : l_ThaelinList)
                l_Thaelin->DespawnOrUnsummon();

            return false;
        }

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_thaelin_tanaan_questgiverAI(creature);
        }

        struct npc_thaelin_tanaan_questgiverAI : public ScriptedAI
        {
            npc_thaelin_tanaan_questgiverAI(Creature* creature) : ScriptedAI(creature)
            {
                m_TimerValues =
                {
                    16000,
                    9000,
                    9000,
                    9000,
                    9000,
                    9000,
                    9000,
                };

                m_Auras =
                {
                    TanaanSpells::SpellIronBastionProgressA,
                    TanaanSpells::SpellIronBastionProgressB,
                    TanaanSpells::SpellIronBastionProgressC,
                    TanaanSpells::SpellIronBastionProgressD,
                    TanaanSpells::SpellIronBastionProgressE,
                    TanaanSpells::SpellIronBastionProgressF,
                    TanaanSpells::SpellIronBastionProgressG
                };

                l_UpdateCounter = 0;
                m_Scene.m_Done = false;
            }

            struct PlayerScene
            {
                uint32 m_Timers[7];
                bool m_Done;
            };

            typedef std::map<uint64, PlayerScene> SceneMap;

            PlayerScene m_Scene;
            SceneMap m_SceneMap;
            std::list<uint64> m_GuidList;
            std::vector<uint32> m_TimerValues;
            std::vector<uint32> m_Auras;
            uint8 l_UpdateCounter;

            void SetGUID(uint64 p_Guid, int32 /*p_Id*/) override
            {
                if (std::find(m_GuidList.begin(), m_GuidList.end(), p_Guid) != m_GuidList.end())
                    return;

                if (m_SceneMap.empty())
                {
                    for (uint8 l_I = 1; l_I < 7; l_I++)
                        m_Scene.m_Timers[l_I] = 0;

                    m_Scene.m_Timers[0] = 16000;
                    m_SceneMap.insert(std::make_pair(p_Guid, m_Scene));

                    return;
                }

                for (SceneMap::iterator l_Itr = m_SceneMap.begin(); l_Itr != m_SceneMap.end(); l_Itr++)
                {
                    if (l_Itr->first != p_Guid)
                    {
                        l_Itr->second.m_Done = false;

                        for (uint8 l_SubItr = 0; l_SubItr < 7; l_SubItr++)
                            l_Itr->second.m_Timers[l_SubItr] = l_SubItr ? 0 : 16000;

                        m_SceneMap.insert(std::make_pair(p_Guid, m_Scene));
                        break;
                    }
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (m_SceneMap.empty())
                    return;

                bool l_RestartLoop = false;

                for (SceneMap::iterator l_Itr = m_SceneMap.begin(); l_Itr != m_SceneMap.end(); l_Itr++)
                {
                    if (l_Itr->second.m_Done)
                        continue;

                    Player* l_Player = me->GetPlayer(*me, l_Itr->first);

                    if (!l_Player)
                        continue;

                    for (uint8 l_SubItr = 0; l_SubItr < 7; l_SubItr++)
                    {
                        if (l_Itr->second.m_Timers[l_SubItr])
                        {
                            if (l_Itr->second.m_Timers[l_SubItr] <= p_Diff)
                            {
                                l_Itr->second.m_Timers[l_SubItr] = 0;

                                if (l_SubItr != 6)
                                    l_Itr->second.m_Timers[l_SubItr + 1] = m_TimerValues[l_SubItr + 1];
                                else
                                {
                                    m_GuidList.push_back(l_Itr->first);
                                    l_Itr = m_SceneMap.erase(l_Itr);
                                    l_RestartLoop = true;
                                    break;
                                }

                                l_Player->AddAura(m_Auras[l_SubItr], l_Player);
                            }
                            else
                                l_Itr->second.m_Timers[l_SubItr] -= p_Diff;
                        }
                    }

                    if (l_RestartLoop)
                        break;
                }
            }
        };
};

/// 300005 - Blackrock Trigger
class npc_black_rock_trigger : public CreatureScript
{
    public:
        npc_black_rock_trigger() : CreatureScript("npc_black_rock_trigger")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_black_rock_triggerAI(creature);
        }

        struct npc_black_rock_triggerAI : public ScriptedAI
        {
            npc_black_rock_triggerAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eEvent
            {
                EventCheckPlayers = 1
            };

            std::map<uint64, uint32> m_PlayerTimers;
            std::set<uint64> m_PlayerGuids;

            void Reset() override
            {
                m_Events.Reset();
            }

            void SetGUID(uint64 p_Guid, int32 /*p_Id*/) override
            {
                if (std::find(m_PlayerGuids.begin(), m_PlayerGuids.end(), p_Guid) == m_PlayerGuids.end())
                    m_PlayerTimers.insert(std::make_pair(p_Guid, 22000));

                m_PlayerGuids.insert(p_Guid);
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                if (!m_PlayerTimers.empty())
                {
                    for (auto l_Itr = m_PlayerTimers.begin(); l_Itr != m_PlayerTimers.end(); l_Itr++)
                    {
                        Player* l_Player = me->GetPlayer(*me, l_Itr->first);

                        if (!l_Player)
                            continue;

                        if (!l_Itr->second)
                        {
                            l_Itr = m_PlayerTimers.erase(l_Itr);

                            if (l_Itr == m_PlayerTimers.end())
                                break;

                            continue;
                        }
                        else
                        {
                            if (l_Itr->second <= p_Diff)
                            {
                                l_Itr->second = 0;

                                {
                                    uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                                    l_RevertPhaseMask |= (TanaanPhases::PhaseGroupPool | TanaanPhases::PhasePoolMobs | TanaanPhases::PhaseLiadrinCordana);
                                    l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                                }
                            }
                            else
                                l_Itr->second -= p_Diff;
                        }
                    }
                }
            }
        };
};

/// 300006 - Final Tanaan Trigger
class npc_final_tanaan_trigger : public CreatureScript
{
    public:
        npc_final_tanaan_trigger() : CreatureScript("npc_final_tanaan_trigger")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_final_tanaan_triggerAI(creature);
        }

        struct npc_final_tanaan_triggerAI : public ScriptedAI
        {
            npc_final_tanaan_triggerAI(Creature* creature) : ScriptedAI(creature) { }

            void MoveInLineOfSight(Unit* p_Unit) override
            {
                if (Player* l_Player = p_Unit->ToPlayer())
                {
                    if (l_Player->GetDistance2d(me) >= 10.0f)
                        return;

                    if (l_Player->GetQuestStatus(TanaanQuests::QuestTheHomeStretchAlly) == QUEST_STATUS_INCOMPLETE || l_Player->GetQuestStatus(TanaanQuests::QuestTheHomeStretchHorde) == QUEST_STATUS_INCOMPLETE)
                    {
                        l_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditBoatsReached, 1);

                        {
                            uint32 l_RevertPhaseMask = l_Player->GetPhaseMask();
                            l_RevertPhaseMask |= (TanaanPhases::PhaseFinalePhase);
                            l_Player->SetPhaseMask(l_RevertPhaseMask, true);
                        }
                    }
                }
            }
        };
};

/// Archmage Khadgar - 78563
class npc_tanaan_khadgar_final : public CreatureScript
{
    public:
        npc_tanaan_khadgar_final() : CreatureScript("npc_tanaan_khadgar_final")
        {
        }

        bool OnQuestReward(Player* p_Player, Creature* p_Creature, const Quest* p_Quest, uint32 /*p_Option*/) override
        {
            switch (p_Quest->GetQuestId())
            {
                case TanaanQuests::QuestTheHomeStretchAlly:
                {
                    if (p_Creature->GetAI())
                        p_Creature->AI()->DoAction(1);

                    Position l_Pos;
                    p_Player->GetPosition(&l_Pos);

                    if (Quest const* l_QuestTemplate = sObjectMgr->GetQuestTemplate(34575)) ///< Step Three: Prophet!
                        p_Player->AddQuest(l_QuestTemplate, p_Player);

                    if (g_SceneAllianceBoatPlayerScript)
                        g_SceneAllianceBoatPlayerScript->m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneAllianceBoat, 63, l_Pos);

                    // Next quest was already force-added above, so true is correct here.
                    return true;
                }
                case TanaanQuests::QuestTheHomeStretchHorde:
                {
                    Position l_Pos;
                    p_Player->GetPosition(&l_Pos);

                    if (Quest const* l_QuestTemplate = sObjectMgr->GetQuestTemplate(33868)) ///< Home of the Frostwolves
                        p_Player->AddQuest(l_QuestTemplate, p_Player);

                    if (g_SceneHordeBoatPlayerScript)
                        g_SceneHordeBoatPlayerScript->m_PlayerSceneInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneHordeBoat, 63, l_Pos);

                    // Next quest was already force-added above, so true is correct here.
                    return true;
                }
                default:
                    // Was `return true` unconditionally (via fallthrough) - nothing here
                    // force-adds a follow-up quest for the unhandled case, so false lets
                    // the client's normal auto-offer-next-quest behavior run instead.
                    return false;
            }
        }
};

/// 300006 - Final Tanaan Trigger
class npc_tanaan_napestone_riverbeast : public CreatureScript
{
    public:
        npc_tanaan_napestone_riverbeast() : CreatureScript("npc_tanaan_napestone_riverbeast")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_napestone_riverbeastAI(creature);
        }

        struct npc_tanaan_napestone_riverbeastAI : public ScriptedAI
        {
            npc_tanaan_napestone_riverbeastAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eDatas
            {
                EventWhipSplash = 1,
                SpellWhipSplash = 167439
            };

            void Reset() override
            {
                m_Events.Reset();
            }

            void EnterCombat(Unit* /*p_Target*/) override
            {
                m_Events.ScheduleEvent(eDatas::EventWhipSplash, 3000);
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                m_Events.Update(p_Diff);

                if (m_Events.ExecuteEvent() == eDatas::EventWhipSplash)
                {
                    if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                        me->CastSpell(l_Target, eDatas::SpellWhipSplash, false);
                    m_Events.ScheduleEvent(eDatas::EventWhipSplash, 12000);
                }
            }
        };
};

/// 300006 - Final Tanaan Trigger
class npc_tanaan_mandragora : public CreatureScript
{
    public:
        npc_tanaan_mandragora() : CreatureScript("npc_tanaan_mandragora")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_mandragoraAI(creature);
        }

        struct npc_tanaan_mandragoraAI : public ScriptedAI
        {
            npc_tanaan_mandragoraAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eDatas
            {
                EventChomp       = 1,
                SpellChomp       = 161533,
                EventImpactSplit = 2,
                SpellImpactSplit = 161299
            };

            void Reset() override
            {
                m_Events.Reset();
            }

            void EnterCombat(Unit* /*p_Target*/) override
            {
                m_Events.ScheduleEvent(eDatas::EventChomp, 3000);
                m_Events.ScheduleEvent(eDatas::EventImpactSplit, 10000);
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                m_Events.Update(p_Diff);

                if (m_Events.ExecuteEvent() == eDatas::EventChomp)
                {
                    if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                        me->CastSpell(l_Target, eDatas::SpellChomp, false);
                    m_Events.ScheduleEvent(eDatas::EventChomp, 20000);
                }
                else if (m_Events.ExecuteEvent() == eDatas::EventImpactSplit)
                {
                    if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM))
                        me->CastSpell(l_Target, eDatas::SpellImpactSplit, false);
                    m_Events.ScheduleEvent(eDatas::EventImpactSplit, 20000);
                }
            }
        };
};

/// 300006 - Final Tanaan Trigger
class npc_tanaan_overseer_gotrigg : public CreatureScript
{
    public:
        npc_tanaan_overseer_gotrigg() : CreatureScript("npc_tanaan_overseer_gotrigg")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_overseer_gotriggAI(creature);
        }

        struct npc_tanaan_overseer_gotriggAI : public ScriptedAI
        {
            npc_tanaan_overseer_gotriggAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eDatas
            {
                EventBurningBody = 1,
                SpellBurningBody = 166401,
                EventBurningRadiance = 2,
                SpellBurningRadiance = 166403
            };

            void Reset() override
            {
                m_Events.Reset();
            }

            void EnterCombat(Unit* /*p_Target*/) override
            {
                /// TALK

                m_Events.ScheduleEvent(eDatas::EventBurningBody, 3000);
                m_Events.ScheduleEvent(eDatas::EventBurningBody, 10000);
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                m_Events.Update(p_Diff);

                if (m_Events.ExecuteEvent() == eDatas::EventBurningBody)
                {
                    if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                        me->AddAura(eDatas::SpellBurningBody, l_Target);
                    m_Events.ScheduleEvent(eDatas::EventBurningBody, 20000);
                }
                else if (m_Events.ExecuteEvent() == eDatas::EventBurningRadiance)
                {
                    me->AddAura(eDatas::SpellBurningRadiance, me);
                    m_Events.ScheduleEvent(eDatas::EventBurningRadiance, 20000);
                }
            }
        };
};

/// 300006 - Final Tanaan Trigger
class npc_tanaan_arena_helper : public CreatureScript
{
    public:
        npc_tanaan_arena_helper() : CreatureScript("npc_tanaan_arena_helper")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_tanaan_overseer_gotriggAI(creature);
        }

        struct npc_tanaan_overseer_gotriggAI : public ScriptedAI
        {
            npc_tanaan_overseer_gotriggAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            enum eDatas
            {
                EventCheckEnnemies = 1
            };

            void Reset() override
            {
                m_Events.Reset();

                if (me->GetAreaId() == 7040 || me->GetAreaId() == 7130)
                    m_Events.ScheduleEvent(eDatas::EventCheckEnnemies, 1000);
            }

            void EnterCombat(Unit* /*p_Target*/) override
            {
                m_Events.CancelEvent(EventCheckEnnemies);
            }

            void EnterEvadeMode() override
            {
                m_Events.ScheduleEvent(eDatas::EventCheckEnnemies, 1000);
            }

            void MovementInform(uint32 p_Type, uint32 /*p_Id*/) override
            {
                if (p_Type != DISTRACT_MOTION_TYPE)
                    return;

                if (Creature* l_ShattrdHandBrwlr = GetClosestCreatureWithEntry(me, 82057, 3.0f))
                {
                    me->SetFacingToObject(l_ShattrdHandBrwlr);
                    AttackStart(l_ShattrdHandBrwlr);
                    me->SetInCombatWith(l_ShattrdHandBrwlr);
                }
            }

            void UpdateAI(uint32 const p_Diff) override
            {
                m_Events.Update(p_Diff);

                if (m_Events.ExecuteEvent() == eDatas::EventCheckEnnemies)
                {
                    if (Creature* l_ShatteredHandBrawler = GetClosestCreatureWithEntry(me, 82057, 80.0f))
                    {
                        if (!l_ShatteredHandBrawler->isInCombat())
                            me->GetMotionMaster()->MoveCharge(l_ShatteredHandBrawler->m_positionX, l_ShatteredHandBrawler->m_positionY, l_ShatteredHandBrawler->m_positionZ, 10.0f);
                    }

                    m_Events.ScheduleEvent(eDatas::EventCheckEnnemies, 1000);
                }
            }
        };
};

/// 237670/237667 - Dark Portal
class go_platform_tanaan : public GameObjectScript
{
    public:
        go_platform_tanaan() : GameObjectScript("go_platform_tanaan") { }

        struct go_platform_tanaanAI : public GameObjectAI
        {
            go_platform_tanaanAI(GameObject* p_Go) : GameObjectAI(p_Go) { }

            void Reset()
            {
                go->SetGoState(GO_STATE_ACTIVE);
                go->SetLootState(GO_ACTIVATED);
            }

        };

        GameObjectAI* GetAI(GameObject* p_Go) const
        {
            return new go_platform_tanaanAI(p_Go);
        }
};

/// Any object that is part of a new phase and needs to be destroyed
class go_platform_tanaan_destroyed : public GameObjectScript
{
public:
	go_platform_tanaan_destroyed() : GameObjectScript("go_platform_tanaan") { }

	struct go_platform_tanaan_destroyedAI : public GameObjectAI
	{
		go_platform_tanaan_destroyedAI(GameObject* p_Go) : GameObjectAI(p_Go) { }

		void Reset()
		{
			go->SetGoState(GO_STATE_ACTIVE);
			go->SetLootState(GO_ACTIVATED);
		}

	};

	GameObjectAI* GetAI(GameObject* p_Go) const
	{
		return new go_platform_tanaan_destroyedAI(p_Go);
	}
};

/// 233104 - Statis Rune
class gob_static_rune : public GameObjectScript
{
    public:
        gob_static_rune() : GameObjectScript("gob_static_rune") { }

        bool OnGossipHello(Player* p_Player, GameObject* p_Gameobject) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestThePortalPower) == QUEST_STATUS_INCOMPLETE && p_Player->GetQuestObjectiveCounter(273936) < 1)
            {
                if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjBurningBladeDestroyed) == 0 ||
                    p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjShatteredHandDestroyed) == 0 ||
                    p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjBlackrockMarkDestroyed) == 0)
                    return true;

                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhaseGulDan | TanaanPhases::PhasePortal);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }

                p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditStatisRuneDestroyed, 1, QUEST_OBJECTIVE_TYPE_NPC, p_Gameobject->GetGUID());
                p_Player->PlayScene(TanaanSceneObjects::SceneGulDanFreedom, p_Player);
            }
            return true;
        }
};

/// 233003 - Iron Horde Gibbet (holds Farseer Drek'Thar / the Alliance equivalent prisoner in the Kargathar Proving Grounds arena)
class go_iron_horde_gibbet : public GameObjectScript
{
    public:
        go_iron_horde_gibbet() : GameObjectScript("go_iron_horde_gibbet") { }

        bool OnGossipHello(Player* p_Player, GameObject* /*p_Gameobject*/) override
        {
            TC_LOG_ERROR("scripts.tanaan", "[ GIBBET DEBUG ] OnGossipHello fired guid=%u, statusHorde=%u, statusAlly=%u, obj272869=%u, obj272833=%u",
                p_Player->GetGUIDLow(),
                p_Player->GetQuestStatus(TanaanQuests::QuestAPotentialAllyHorde),
                p_Player->GetQuestStatus(TanaanQuests::QuestAPotentialAlly),
                p_Player->GetQuestObjectiveCounter(272869),
                p_Player->GetQuestObjectiveCounter(272833));

            if (p_Player->GetQuestStatus(TanaanQuests::QuestAPotentialAllyHorde) == QUEST_STATUS_INCOMPLETE)
            {
                if (!p_Player->GetQuestObjectiveCounter(272869))
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseExarchMalaadar);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    p_Player->QuestObjectiveSatisfy(78996, 1);
                }
            }
            else if (p_Player->GetQuestStatus(TanaanQuests::QuestAPotentialAlly) == QUEST_STATUS_INCOMPLETE)
            {
                if (!p_Player->GetQuestObjectiveCounter(272833))
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask |= (TanaanPhases::PhaseExarchMalaadar);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    p_Player->QuestObjectiveSatisfy(79537, 1);
                }
            }

            return true;
        }
};

/// 229325/229350 - Bleeding Hollow Cages
class go_bleeding_hollow_cage : public GameObjectScript
{
    public:
        go_bleeding_hollow_cage() : GameObjectScript("go_bleeding_hollow_cage") { }

        bool OnGossipHello(Player* p_Player, GameObject* p_Gameobject) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestBledDryAlly) == QUEST_STATUS_INCOMPLETE || p_Player->GetQuestStatus(TanaanQuests::QuestBledDryHorde) == QUEST_STATUS_INCOMPLETE)
            {
                this->OnDamaged(p_Gameobject, p_Player);

                /// Eastern Cage
                if (p_Gameobject->GetEntry() == TanaanGameObjects::GobEasternCage)
                {
                    if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjEasternCageOpened) >= 1)
                        return true;

                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseEasternCageHorde | TanaanPhases::PhaseEasternCageAlly);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    p_Player->KilledMonsterCredit(TanaanKillCredits::CreditEasternCageOpened);
                    p_Player->KilledMonsterCredit(78529);
                    p_Player->PlayScene(TanaanSceneObjects::SceneEasterCage, p_Player);
                }
                /// Southest Cage
                else if (p_Gameobject->GetEntry() == TanaanGameObjects::GobSouthernCage)
                {
                    if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjSouthernCageOpened) >= 1)
                        return true;

                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseSouthernCageHorde | TanaanPhases::PhaseSouthernCageAlly);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }
                    p_Player->KilledMonsterCredit(TanaanKillCredits::CreditSouthernCageOpened);
                    p_Player->KilledMonsterCredit(85141);
                    p_Player->PlayScene(TanaanSceneObjects::SceneSouthernCage, p_Player);
                }
            }
            return true;
        }
};

/// 233056/233057 - Mark of the Shadowmoon/Bleeding Hollow
class gob_mark_of_tanaan : public GameObjectScript
{
    public:
        gob_mark_of_tanaan() : GameObjectScript("gob_mark_of_tanaan") { }

        bool OnGossipHello(Player* p_Player, GameObject* p_Gameobject) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestOnslaughtEnd) == QUEST_STATUS_INCOMPLETE)
            {
                /// Shadowmoon Gob (Cho'Gall)
                if (p_Gameobject->GetEntry() == TanaanGameObjects::GobMarkOfShadowmoon)
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseChoGall);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                    if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjNorthernSpireDisabled) >= 1)
                        return true;

					p_Player->CancelStandaloneScene(TanaanSceneObjects::SceneLightingSpireNorth);
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditNorthernSpireDisabled, 1);
                    p_Player->PlayScene(TanaanSceneObjects::SceneChoGallsFreedom, p_Player);
                }
                /// Bleeding Hollow Gob (Teron'Gor)
                else if (p_Gameobject->GetEntry() == TanaanGameObjects::GobMarkOfBleedingHollow)
                {
                    {
                        uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                        l_RevertPhaseMask &= ~(TanaanPhases::PhaseTeronGor);
                        p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                    }

                    if (p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjSouthernSpireDisabled) >= 1)
                        return true;

					p_Player->CancelStandaloneScene(TanaanSceneObjects::SceneLightingSpireSouth);
                    p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditSouthernSpireDisabled, 1);
                    p_Player->PlayScene(TanaanSceneObjects::SceneTeronGorsFreedom, p_Player);
                }
            }
            return true;
        }
};

/// 231066 - Makeshift Plunger
class gob_makeshift_plunger : public GameObjectScript
{
    public:
        gob_makeshift_plunger() : GameObjectScript("gob_makeshift_plunger") { }

        bool OnGossipHello(Player* p_Player, GameObject* /*p_Gameobject*/) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestTheGunpowderPlot) == QUEST_STATUS_INCOMPLETE)
            {
                if (!p_Player->GetQuestObjectiveCounter(273294))
                    return true;

                Position l_Pos;
                p_Player->GetPosition(&l_Pos);
                p_Player->RemoveAura(162676);
                p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditMakeShiftPlunger, 1);

                g_GunpowderPlotPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneBuildingExplosion, 16, l_Pos);
            }
            return true;
        }
};

/// 231261 - Worldbreaker Side Turret
class gob_worldbreaker_side_turret : public GameObjectScript
{
    public:
        gob_worldbreaker_side_turret() : GameObjectScript("gob_worldbreaker_side_turret")
        {
        }

        bool OnGossipHello(Player* p_Player, GameObject* /*p_Gameobject*/) override
        {
            if (p_Player->GetQuestStatus(34445) == QUEST_STATUS_INCOMPLETE && !p_Player->GetQuestObjectiveCounter(273388))
            {
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask &= ~(TanaanPhases::PhaseCannonTurret);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
                p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditEnterWorldbreakerTurret, 1);

                Position l_Pos;
                p_Player->GetPosition(&l_Pos);

                if (!g_TasteOfIronPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()])
                {
                    g_TasteOfIronPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()] = p_Player->PlayStandaloneScene(TanaanSceneObjects::SceneShootingGallery, 63, l_Pos);
                    p_Player->AddAura(TanaanSpells::SpellTasteOfIronGameAura, p_Player);
                }
            }
            return true;
        }

        struct gob_worldbreaker_side_turretAI : public GameObjectAI
        {
            gob_worldbreaker_side_turretAI(GameObject* p_Go) : GameObjectAI(p_Go) { go->SetCancelAnim(true); }
        };

        GameObjectAI* GetAI(GameObject* p_Go) const override
        {
            return new gob_worldbreaker_side_turretAI(p_Go);
        }
};

/// 232538 - Main Cannon Trigger
class gob_main_cannon_trigger : public GameObjectScript
{
    public:
        gob_main_cannon_trigger() : GameObjectScript("gob_main_cannon_trigger")
        {
        }

        bool OnGossipHello(Player* p_Player, GameObject* /*p_Gameobject*/) override
        {
            if (p_Player->GetQuestStatus(TanaanQuests::QuestATasteOfIron) == QUEST_STATUS_INCOMPLETE && p_Player->GetQuestObjectiveCounter(TanaanQuestObjectives::ObjIronHordeSlain) >= 200)
            {
                if (uint32 l_SceneInstance = g_TasteOfIronPlayerScript->m_PlayerSceneFirstInstanceId[p_Player->GetGUID()])
                    p_Player->CancelStandaloneScene(l_SceneInstance);

                p_Player->SendMovieStart(TanaanMovies::MovieDoorDestruction);
                p_Player->QuestObjectiveSatisfy(TanaanKillCredits::CreditMainCannonTrigger, 1);
                {
                    uint32 l_RevertPhaseMask = p_Player->GetPhaseMask();
                    l_RevertPhaseMask |= (TanaanPhases::PhasePortalDestroyed);
                    p_Player->SetPhaseMask(l_RevertPhaseMask, true);
                }
            }
            return false;
        }
};

/// 165988 - Inferno
class spell_tanaan_inferno : public SpellScriptLoader
{
    public:
        spell_tanaan_inferno() : SpellScriptLoader("spell_tanaan_inferno") { }

        class spell_tanaan_inferno_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_tanaan_inferno_SpellScript)

            void HandleDummy(SpellEffIndex /*p_EffIndex*/)
            {
                Unit* l_Caster = GetCaster();

                if (!l_Caster || l_Caster->GetTypeId() != TYPEID_PLAYER)
                    return;

                if (g_BlazeOfGloryPlayerScript)
                    g_BlazeOfGloryPlayerScript->OnCastInferno(l_Caster->ToPlayer());
            }

            void Register()
            {
                OnEffectLaunch += SpellEffectFn(spell_tanaan_inferno_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_tanaan_inferno_SpellScript();
        }
};

/// Faction quest givers of the Bled Dry hub: each Horde giver stands exactly on its Alliance twin
/// (Korag 78573 / Taag 81762 at 3990.8, -2553.8 and Ashka 81761 / Rephuura 81763 at 3991.3, -2552.4;
/// uwow stacks them the same way, the retail client only shows each faction its own). Seeing both
/// meant clicking the stack often picked the other faction's NPC. The other faction's giver is hidden
/// for each player (personal invisibility list, as used for the quest-accept hides below); GMs see all.
struct npc_tanaan_faction_quest_giverAI : public ScriptedAI
{
    npc_tanaan_faction_quest_giverAI(Creature* p_Creature, TeamId p_Team) : ScriptedAI(p_Creature), m_Team(p_Team) { }

    TeamId m_Team;

    void MoveInLineOfSight(Unit* p_Who) override
    {
        Player* l_Player = p_Who->ToPlayer();
        if (!l_Player || l_Player->isGameMaster() || l_Player->GetTeamId() == m_Team
            || me->IsPlayerInPersonnalInvisibilityList(l_Player->GetGUID()))
            return;

        me->AddPlayerInPersonnalInvisibilityList(l_Player->GetGUID());
        me->DestroyForPlayer(l_Player);
    }
};

/// 78573 - Bled Dry (Horde) quest giver. Starter only (verified via
/// creature_queststarter/creature_questender - never an ender for any other
/// quest), turned in at a different NPC (78559), so safe to hide
/// permanently for this player once accepted.
class npc_tanaan_bled_dry_horde_giver : public CreatureScript
{
    public:
        npc_tanaan_bled_dry_horde_giver() : CreatureScript("npc_tanaan_bled_dry_horde_giver") { }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_tanaan_faction_quest_giverAI(p_Creature, TEAM_HORDE);
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, Quest const* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestBledDryHorde)
            {
                p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                p_Creature->DestroyForPlayer(p_Player);

                if (g_TanaanHideRestorePlayerScript)
                    g_TanaanHideRestorePlayerScript->m_BledDryGiverGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
            }

            return false;
        }
};

/// 81762 - Taag, Bled Dry (Ally) quest giver. DB ScriptName was already set
/// to npc_tanaan_taag but matched no class anywhere in the source tree - the
/// spawn had no scripted behavior at all. Starter only (verified), turned in
/// at a different NPC (78559), safe to hide permanently once accepted.
class npc_tanaan_taag : public CreatureScript
{
    public:
        npc_tanaan_taag() : CreatureScript("npc_tanaan_taag") { }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_tanaan_faction_quest_giverAI(p_Creature, TEAM_ALLIANCE);
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, Quest const* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestBledDryAlly)
            {
                p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                p_Creature->DestroyForPlayer(p_Player);

                if (g_TanaanHideRestorePlayerScript)
                    g_TanaanHideRestorePlayerScript->m_BledDryGiverGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
            }

            return false;
        }
};

/// 81761 - Ashka, Vengeance for the Fallen (Horde, 35241) quest giver. Starter only
/// (verified), turned in at a different NPC (78553 Thrall), safe to hide
/// permanently once accepted.
class npc_tanaan_ashka : public CreatureScript
{
    public:
        npc_tanaan_ashka() : CreatureScript("npc_tanaan_ashka") { }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_tanaan_faction_quest_giverAI(p_Creature, TEAM_HORDE);
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, Quest const* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestVengeanceForTheFallenHorde)
            {
                p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                p_Creature->DestroyForPlayer(p_Player);

                if (g_TanaanHideRestorePlayerScript)
                    g_TanaanHideRestorePlayerScript->m_VengeanceGiverGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
            }

            return false;
        }
};

/// 81763 - Rephuura, Vengeance for the Fallen (Alliance, 35242) quest giver. Starter
/// only (verified), turned in at a different NPC (78554 Vindicator Maraad), safe to hide
/// permanently once accepted.
class npc_tanaan_rephuura : public CreatureScript
{
    public:
        npc_tanaan_rephuura() : CreatureScript("npc_tanaan_rephuura") { }

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_tanaan_faction_quest_giverAI(p_Creature, TEAM_ALLIANCE);
        }

        bool OnQuestAccept(Player* p_Player, Creature* p_Creature, Quest const* p_Quest) override
        {
            if (p_Quest->GetQuestId() == TanaanQuests::QuestVengeanceForTheFallenAlly)
            {
                p_Creature->AddPlayerInPersonnalInvisibilityList(p_Player->GetGUID());
                p_Creature->DestroyForPlayer(p_Player);

                if (g_TanaanHideRestorePlayerScript)
                    g_TanaanHideRestorePlayerScript->m_VengeanceGiverGuid[p_Player->GetGUID()] = p_Creature->GetGUID();
            }

            return false;
        }
};

#ifndef __clang_analyzer__
void AddSC_tanaan_jungle()
{
    TC_LOG_ERROR("scripts.tanaan", "[ TANAAN DEBUG ] AddSC_tanaan_jungle() is executing - TanaanIntro scripts are being registered.");

    new npc_archmage_khadgar();
    new npc_generic_tanaan_guardian();
    new npc_iron_grunt();
    new npc_iron_gronnling();
    new npc_gul_dan_trigger();
	new npc_hansel_trigger();
	new npc_thaelin_trigger();
    new npc_tormented_soul();
    new npc_tanaan_ariok();
    new npc_bleeding_hollow_sauvage();
    new npc_blood_ritual_orb();
    new npc_archmage_khadgar_bridge();
    new npc_tanaan_khadgar_bridge();
    new npc_kargath_bladefist();
    new npc_shattered_hand_brawler();
    new npc_archmage_khadgar_shadowmoon();
    new npc_tanaan_ungra();
    new npc_taskmaster_gurran();
    new npc_ankova_the_fallen();
    new npc_tanaan_yrel_summon();
    new npc_tanaan_yrel();
    new npc_exarch_maladaar_tanaan_cave();
    new npc_keli_dan_the_breaker();
    new npc_cordana_felsong_blackrock();
    new npc_lady_liadrin_blackrock();
    new npc_blackrock_grunt();
    new npc_ogron_warcrusher();
    new npc_farseer_drek_thar();
    new npc_thaelin_darkanvil_tanaan();
    new npc_tanaan_gogluk();
    new npc_tanaan_gogluk_adds();
    new npc_thaelin_tanaan_questgiver();
    new npc_black_rock_trigger();
    new npc_final_tanaan_trigger();
    new npc_tanaan_khadgar_final();
    new npc_tanaan_bled_dry_horde_giver();
    new npc_tanaan_taag();
    new npc_tanaan_ashka();
    new npc_tanaan_rephuura();
    new npc_tanaan_napestone_riverbeast();
    new npc_tanaan_mandragora();
    new npc_tanaan_overseer_gotrigg();
    new npc_tanaan_arena_helper();
	new npc_cho_gall_trigger();
	new npc_teron_gor_trigger();
    new gob_static_rune();
    new go_platform_tanaan();
    // go_platform_tanaan_destroyed registers itself under the same name as go_platform_tanaan
    // ("go_platform_tanaan"), so ScriptMgr silently drops it; the class is identical and not registered.
    new go_bleeding_hollow_cage();
    new go_iron_horde_gibbet();
    new gob_mark_of_tanaan();
    new gob_makeshift_plunger();
    new gob_worldbreaker_side_turret();
    new gob_main_cannon_trigger();
    new map_dark_portal_entrance();
    new playerScript_enter_tanaan();
    new playerScript_add_tanaan_for_max_level();
    new playerScript_quests_custom_gestion();

    new spell_tanaan_inferno();

	/// Bosses
	//new boss_supreme_lord_kazzak();

    g_TanaanHideRestorePlayerScript = new playerScript_tanaan_hide_restore();
    g_BlazeOfGloryPlayerScript      = new playerScript_blaze_of_glory();
    g_APotentialAllyPlayerScript    = new playerScript_a_potential_ally();
    g_KillYourHundredPlayerScript   = new playerScript_kill_your_hundred();
    g_CaveInScript                  = new playerScript_cave_in();
    g_CavernTeleportPlayerScript    = new playerScript_cavern_teleport();
    g_MapShiftPlayerScript          = new playerScript_map_shift();
    g_GunpowderPlotPlayerScript     = new playerScript_gunpowder_plot();
    g_TasteOfIronPlayerScript       = new playerScript_taste_of_iron();
    g_TheHomeStretchPlayerScript    = new playerScript_the_home_stretch();
    g_BridgeDestructionPlayerScript = new playerscript_bridge_destruction();
    g_SceneAllianceBoatPlayerScript = new playerScript_scene_alliance_boat();
    g_SceneHordeBoatPlayerScript    = new playerScript_scene_horde_boat();
}
#endif
