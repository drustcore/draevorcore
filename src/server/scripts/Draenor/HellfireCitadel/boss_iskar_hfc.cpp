///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_iskar_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Shadow-Lord Iskar - 90316  (Hellfire Citadel - Bastion of Shadows)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  - Eye of Anzu: oyuncular arasinda pas edilen obje; tutan kisi fazli
///    tehditleri gorur/vurabilir. (Alt sistem - asagidaki nota bak.)
///  - Fel Chakram: 3 oyuncuya seken çakram.
///  - Focused Blast: 12 sn kanalli, onundeki hedefler arasinda bolunen fel isini (soak).
///  - Phantasmal Wounds: kanamali fantazmal civiler.
///  - Phantasmal Obliteration: birden fazla hedefe Phantasmal Fel Bomb.
///  - Chains of Despair / Dark Bindings: oyuncu çiftlerini zincirler.
///
/// GOZDEN GECIRME NOTU: Eye of Anzu pas mekanigi ve Uncontrolled Radiance
/// (goz tutulmazsa artan hasar) ayri obje/aura alt sistemi ister; bu surumde
/// boss'un dogrudan cast'leri var. Timer'lar "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Shadow-Lord Iskar - 90316
class boss_iskar_hfc : public CreatureScript
{
public:
	boss_iskar_hfc() : CreatureScript("boss_iskar_hfc") {}

	enum eTalks
	{
		TalkIntro	= 0,
		TalkAggro	= 1,
		TalkSlay	= 2,
		TalkDeath	= 3,
		TalkWipe	= 4
	};

	enum eSpells
	{
		/// WoWhead WoD (6.2) spell ID'leri (dogrulandi)
		SpellFelChakram				= 182173,	/// Fel Chakram
		SpellFocusedBlast			= 181912,	/// Focused Blast (soak)
		SpellPhantasmalWounds		= 182323,	/// Phantasmal Wounds
		SpellPhantasmalObliteration	= 179218,	/// Phantasmal Obliteration
		SpellChainsOfDespair		= 185456	/// Chains of Despair (-> Dark Bindings 185510)
	};

	enum eEvents
	{
		EventFelChakram				= 1,
		EventFocusedBlast			= 2,
		EventPhantasmalWounds		= 3,
		EventPhantasmalObliteration	= 4,
		EventChainsOfDespair		= 5,
		EventBerserk				= 6
	};

	struct boss_iskar_hfcAI : public BossAI
	{
		boss_iskar_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataIskar)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;

		void Reset() override
		{
			m_Events.Reset();
			ClearDelayedOperations();
			summons.DespawnAll();

			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);

			_Reset();

			if (m_Instance != nullptr)
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
		}

		void KilledUnit(Unit* p_Who) override
		{
			if (p_Who != nullptr && p_Who->IsPlayer())
				Talk(eTalks::TalkSlay);
		}

		void JustReachedHome() override
		{
			Talk(eTalks::TalkWipe);

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
				m_Instance->SetBossState(eCitadelDatas::DataIskar, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			m_Events.ScheduleEvent(eEvents::EventPhantasmalWounds,		 7 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventFelChakram,			12 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventChainsOfDespair,		18 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventPhantasmalObliteration,24 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventFocusedBlast,			30 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,				 7 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataIskar, EncounterState::IN_PROGRESS);
			}
		}

		void JustDied(Player* /*p_Player*/)
		{
			_JustDied();
			Talk(eTalks::TalkDeath);
			summons.DespawnAll();

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
				m_Instance->SetBossState(eCitadelDatas::DataIskar, EncounterState::DONE);
			}
		}

		void JustSummoned(Creature* p_Summon) override
		{
			summons.Summon(p_Summon);
		}

		void CastOnRandom(uint32 p_SpellID)
		{
			if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
				me->CastSpell(l_Target, p_SpellID, false);
		}

		void UpdateAI(uint32 const p_Diff) override
		{
			if (!UpdateVictim())
				return;

			m_Events.Update(p_Diff);

			if (me->HasUnitState(UnitState::UNIT_STATE_CASTING))
				return;

			switch (m_Events.ExecuteEvent())
			{
				case eEvents::EventPhantasmalWounds:
				{
					CastOnRandom(eSpells::SpellPhantasmalWounds);
					m_Events.ScheduleEvent(eEvents::EventPhantasmalWounds, 20 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventFelChakram:
				{
					CastOnRandom(eSpells::SpellFelChakram);
					m_Events.ScheduleEvent(eEvents::EventFelChakram, 22 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventChainsOfDespair:
				{
					me->CastSpell(me, eSpells::SpellChainsOfDespair, false);
					m_Events.ScheduleEvent(eEvents::EventChainsOfDespair, 28 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventPhantasmalObliteration:
				{
					me->CastSpell(me, eSpells::SpellPhantasmalObliteration, false);
					m_Events.ScheduleEvent(eEvents::EventPhantasmalObliteration, 30 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventFocusedBlast:
				{
					CastOnRandom(eSpells::SpellFocusedBlast);
					m_Events.ScheduleEvent(eEvents::EventFocusedBlast, 35 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventBerserk:
				{
					me->AddAura(eCitadelSpells::Berserker, me);
					break;
				}
				default:
					break;
			}

			DoMeleeAttackIfReady();
		}
	};

	CreatureAI* GetAI(Creature* p_Creature) const override
	{
		return new boss_iskar_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_iskar_hfc()
{
	/// Boss
	new boss_iskar_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
