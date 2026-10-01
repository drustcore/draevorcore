////////////////////////////////////////////////////////////////////////////////
//
// Project-Hellscream https://hellscream.org
// Copyright (C) 2018-2020 Project-Hellscream-6.2
// Discord https://discord.gg/CWCF3C9
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptPCH.h"
#include "ScriptedEscortAI.h"
#include "frostfire_ridge.h"
#include "Garrison/GarrisonScriptData.hpp"
#include "GarrisonMgr.hpp"

// 80167 - Groog
class npc_groog : public CreatureScript
{
    public:
        npc_groog() : CreatureScript("npc_groog") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_groogAI(creature);
        }

        struct npc_groogAI : public ScriptedAI
        {
            npc_groogAI(Creature* creature) : ScriptedAI(creature) { }

            EventMap m_Events;

            void Reset()
            {
                me->setFaction(14);
            }

            void EnterCombat(Unit* /*p_Victim*/)
            {
                m_Events.Reset();

                m_Events.ScheduleEvent(FrostfireRidgeEvents::EventEarthrendingSlam, 3000);
                m_Events.ScheduleEvent(FrostfireRidgeEvents::EventRampage, 7000);
            }

            void UpdateAI(uint32 const p_Diff)
            {
                m_Events.Update(p_Diff);

                if (me->HasUnitState(UNIT_STATE_CASTING) || !UpdateVictim())
                    return;

                switch (m_Events.ExecuteEvent())
                {
                    case FrostfireRidgeEvents::EventEarthrendingSlam:
                        me->CastSpell(me, FrostfireRidgeSpells::SpellEarthrendingSlam, false);
                        m_Events.ScheduleEvent(FrostfireRidgeEvents::EventEarthrendingSlam, 15000);
                        break;
                    case FrostfireRidgeEvents::EventRampage:
                        me->AddAura(FrostfireRidgeSpells::SpellRampage, me);
                        m_Events.ScheduleEvent(FrostfireRidgeEvents::EventRampage, 15000);
                        break;
                }

                DoMeleeAttackIfReady();
            }
        };
};

/// Rampage - 148852
class spell_groog_rampage : public SpellScriptLoader
{
    public:
        spell_groog_rampage() : SpellScriptLoader("spell_groog_rampage") { }

        class spell_groog_rampage_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_groog_rampage_AuraScript)

            void OnTick(AuraEffect const* /*aurEff*/)
            {
                Unit* l_Caster = GetCaster();

                if (!l_Caster)
                    return;

                PreventDefaultAction();

                std::list<Player*> l_PlayerList;
                l_Caster->GetPlayerListInGrid(l_PlayerList, 2.0f);

                l_Caster->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);

                for (Player* l_Player : l_PlayerList)
                {
                    if (l_Player->HasUnitState(UNIT_STATE_ROOT))
                        continue;

                    if (l_Player->IsNonMeleeSpellCasted(true))
                        l_Player->InterruptNonMeleeSpells(true);

                    l_Player->KnockbackFrom(l_Player->m_positionX, l_Player->m_positionY, 10.0f, 10.0f);
                    l_Player->SetKnockBackTime(getMSTime());

                }
            }

            void Register()
            {
                OnEffectPeriodic += AuraEffectPeriodicFn(spell_groog_rampage_AuraScript::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
            }
        };

        AuraScript* GetAuraScript() const
        {
            return new spell_groog_rampage_AuraScript();
        }
};

/// Thaw - 159348
class spell_quest_frostfire_ridge_thaw : public SpellScriptLoader
{
    enum
    {
        KillCredit = 78870
    };

    public:
        /// Constructor
        spell_quest_frostfire_ridge_thaw() : SpellScriptLoader("spell_quest_frostfire_ridge_thaw") { }

        class spell_quest_frostfire_ridge_thaw_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_quest_frostfire_ridge_thaw_SpellScript);

            void HandleDummy(SpellEffIndex /*p_EffIndex*/)
            {
                Unit* l_Caster = GetCaster();
                Unit* l_Target = GetHitUnit();

                if (l_Caster && l_Target && l_Caster->IsPlayer())
                {
                    if (l_Target->GetEntry() == FrostfireRidgeCreatures::FrostWolfHowler)
                    {
                        l_Caster->ToPlayer()->KilledMonsterCredit(KillCredit);
                        l_Target->ToCreature()->DespawnOrUnsummon(0);
                    }
                }
            }

            /// Register all effect
            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_quest_frostfire_ridge_thaw_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        /// Get spell script
        SpellScript* GetSpellScript() const override
        {
            return new spell_quest_frostfire_ridge_thaw_SpellScript();
        }
};

/// Spear Throw - 156304 (Barbed Harpoon 109082, quest 34070 "At the End of Your Rope")
/// The harpoon pulls a Thunderlord Sky Rider out of the air: it drops to the ground and goes for the thrower,
/// who then has to kill it for the quest credit (objective = kill 77111).
class spell_quest_frostfire_ridge_spear_throw : public SpellScriptLoader
{
    public:
        /// Constructor
        spell_quest_frostfire_ridge_spear_throw() : SpellScriptLoader("spell_quest_frostfire_ridge_spear_throw") { }

        class spell_quest_frostfire_ridge_spear_throw_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_quest_frostfire_ridge_spear_throw_SpellScript);

            void HandleHit(SpellEffIndex /*p_EffIndex*/)
            {
                Unit* l_Caster = GetCaster();
                Creature* l_Target = GetHitCreature();

                if (!l_Caster || !l_Target || !l_Caster->IsPlayer() || !l_Target->isAlive())
                    return;

                if (l_Target->GetEntry() != FrostfireRidgeCreatures::ThunderlordSkyRider)
                    return;

                l_Target->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                l_Target->SetCanFly(false);
                l_Target->SetDisableGravity(false);

                /// Chase goes in the active motion slot and the fall in the controlled one,
                /// so the rider first drops to the ground and then runs at the thrower
                if (l_Target->IsAIEnabled)
                    l_Target->AI()->AttackStart(l_Caster);

                l_Target->GetMotionMaster()->MoveFall();
            }

            /// Register all effect
            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_quest_frostfire_ridge_spear_throw_SpellScript::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
            }
        };

        /// Get spell script
        SpellScript* GetSpellScript() const override
        {
            return new spell_quest_frostfire_ridge_spear_throw_SpellScript();
        }
};

/// Captured Frost Wolf - 73284
class npc_frostfire_ridge_captured_frost_wolf : public CreatureScript
{
    enum
    {
        BonusObjectiveGrimfrostHill = 33145,
        CapturedFrostWolf = 73284
    };

    public:
        npc_frostfire_ridge_captured_frost_wolf() : CreatureScript("npc_frostfire_ridge_captured_frost_wolf") { }

        struct npc_frostfire_ridge_captured_frost_wolfAI : public ScriptedAI
        {
            npc_frostfire_ridge_captured_frost_wolfAI(Creature* p_Creature) : ScriptedAI(p_Creature) { }

            void OnSpellClick(Unit* p_Unit) override
            {
                if (p_Unit->IsPlayer() && p_Unit->ToPlayer()->HasQuest(BonusObjectiveGrimfrostHill))
                {
                    p_Unit->ToPlayer()->KilledMonsterCredit(CapturedFrostWolf);
                    me->DespawnOrUnsummon(0);
                }
            }
        };

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_frostfire_ridge_captured_frost_wolfAI(p_Creature);
        }
};

class npc_frostfire_ridge_in_the_shadow_of_giants : public CreatureScript
{
    public:
        npc_frostfire_ridge_in_the_shadow_of_giants() : CreatureScript("npc_frostfire_ridge_in_the_shadow_of_giants") { }

        struct npc_frostfire_ridge_in_the_shadow_of_giantsAI : public ScriptedAI
        {
            npc_frostfire_ridge_in_the_shadow_of_giantsAI(Creature* p_Creature) : ScriptedAI(p_Creature) { }

            void OnSpellClick(Unit* p_Unit) override
            {
                TC_LOG_INFO("server.worldserver", "Shadow of Giants: spell-click reached NPC entry %u GUID %llu from unit %llu.", me->GetEntry(), me->GetGUID(), p_Unit->GetGUID());

                if (p_Unit->IsPlayer() && p_Unit->ToPlayer()->HasQuest(32983))
                {
                    TC_LOG_INFO("server.worldserver", "Shadow of Giants: granting quest 32983 credit for NPC entry %u.", me->GetEntry());
                    p_Unit->ToPlayer()->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
                    me->DespawnOrUnsummon(0);
                }
            }
        };

        CreatureAI* GetAI(Creature* p_Creature) const override
        {
            return new npc_frostfire_ridge_in_the_shadow_of_giantsAI(p_Creature);
        }
};

/// 233664 - Master Surveyor
/// "Establish Your Garrison" (34378) objective type is QUEST_OBJECTIVE_TYPE_GO on this
/// GameObject's own entry, but its gameobject_template.type is GAMEOBJECT_TYPE_SPELLCASTER
/// (22) - GameObject::Use() only auto-satisfies QUEST_OBJECTIVE_TYPE_GO objectives for
/// GAMEOBJECT_TYPE_GOOBER, so the credit must be granted manually here, matching the same
/// pattern used by other Draenor GO scripts (spires_of_arak.cpp, gorgrond.cpp).
class go_frostridge_master_surveyor : public GameObjectScript
{
    public:
        go_frostridge_master_surveyor() : GameObjectScript("go_frostridge_master_surveyor") { }

        bool OnGameObjectSpellCasterUse(const GameObject* p_GameObject, Player* p_User) const override
        {
            /// Only a Horde player on "Establish Your Garrison" may use the Surveyor - same gate as the Alliance
            /// counterpart (gossip 16871 of Baros Alexston requires 34586 taken). Returning true also skips the
            /// GO's default spell 161033, which credits the Alliance objective 79757.
            if (p_User && (p_User->GetTeamId() != TEAM_HORDE
                || p_User->GetQuestStatus(MS::Garrison::Quests::QUEST_ETABLISH_YOUR_GARRISON_H) != QUEST_STATUS_INCOMPLETE))
                return true;

            if (p_User)
            {
                p_User->QuestObjectiveSatisfy(p_GameObject->GetEntry(), 1, QUEST_OBJECTIVE_TYPE_GO, p_GameObject->GetGUID());

                // Retail behaviour: using the Master Surveyor is what actually creates the
                // player's Garrison instance, plays the construction movie and teleports them
                // in - mirrors npc_GarrisonFord::OnGossipSelect (GarrisonNPC.cpp), which already
                // implements this same sequence for the Alliance side using the same
                // MS::Garrison::gGarrisonCreationCoords[TEAM_HORDE] entry.
                if (!p_User->GetGarrison())
                {
                    p_User->CreateGarrison();

                    if (MS::Garrison::Manager* l_Garrison = p_User->GetGarrison())
                    {
                        uint32 l_MovieID = l_Garrison->GetGarrisonSiteLevelEntry()->MovieID;
                        uint32 l_MapID   = l_Garrison->GetGarrisonSiteLevelEntry()->MapID;
                        uint32 l_TeamID  = p_User->GetTeamId();

                        p_User->AddMovieDelayedTeleport(l_MovieID, l_MapID,
                            MS::Garrison::gGarrisonCreationCoords[l_TeamID][0],
                            MS::Garrison::gGarrisonCreationCoords[l_TeamID][1],
                            MS::Garrison::gGarrisonCreationCoords[l_TeamID][2],
                            MS::Garrison::gGarrisonCreationCoords[l_TeamID][3]);
                        p_User->SendMovieStart(l_MovieID);
                    }
                }
            }

            return true;
        }
};

#ifndef __clang_analyzer__
void AddSC_frostfire_ridge()
{
    new npc_groog();
    new spell_groog_rampage();
    new spell_quest_frostfire_ridge_thaw();
    new spell_quest_frostfire_ridge_spear_throw();
    new npc_frostfire_ridge_captured_frost_wolf();
    new npc_frostfire_ridge_in_the_shadow_of_giants();
    new go_frostridge_master_surveyor();
}
#endif