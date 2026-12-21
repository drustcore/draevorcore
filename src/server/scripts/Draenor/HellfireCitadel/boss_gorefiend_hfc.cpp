///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_gorefiend_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Gorefiend - 91809  (Hellfire Citadel - Halls of Blood)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  - Shadow of Death: hedefi 5 sn sonra oldurur; oyuncu Gorefiend'in icinde
///    (ruh dunyasi) spirit olarak devam eder. Imza mekanik.
///  - Touch of Doom: 8 sn sonra patlayan, mesafeye bagli AoE golge hasari.
///  - Shared Fate: bir oyuncuyu kokeler ve 3 oyuncuya baglar.
///  - Surging Shadows: her oyuncu çevresine golge darbesi yayar.
///  - Crushing Darkness: zincirleme golge patlamalari.
///  - Feast of Souls: çok fazla oyuncu sindirilince yukselen raid hasari.
///
/// GOZDEN GECIRME NOTU: ruh-dunyasi (ice girme) fazi ve oradaki add'ler
/// (Fel Fury, Doom Well, Raging Charge, Resisting/Digested) ayri alan + spawn
/// verisi ister; bu surumde boss'un ana-dunya cast'leri var. Timer'lar "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Gorefiend - 91809
class boss_gorefiend_hfc : public CreatureScript
{
public:
	boss_gorefiend_hfc() : CreatureScript("boss_gorefiend_hfc") {}

	enum eTalks
	{
		TalkIntro		= 0,
		TalkAggro		= 1,
		TalkSlay		= 2,
		TalkDeath		= 3,
		TalkWipe		= 4,
		TalkShadow		= 5
	};

	enum eSpells
	{
		/// WoWhead WoD (6.2) spell ID'leri (dogrulandi)
		SpellShadowOfDeath		= 179864,	/// Shadow of Death
		SpellTouchOfDoom		= 189434,	/// Touch of Doom
		SpellSharedFate			= 179909,	/// Shared Fate
		SpellSurgingShadows		= 182052,	/// Surging Shadows
		SpellCrushingDarkness	= 180017,	/// Crushing Darkness
		SpellFeastOfSouls		= 181973	/// Feast of Souls (ramp)
	};

	enum eEvents
	{
		EventShadowOfDeath		= 1,
		EventTouchOfDoom		= 2,
		EventSharedFate			= 3,
		EventSurgingShadows		= 4,
		EventCrushingDarkness	= 5,
		EventBerserk			= 6
	};

	struct boss_gorefiend_hfcAI : public BossAI
	{
		boss_gorefiend_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataGorefiend)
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
				m_Instance->SetBossState(eCitadelDatas::DataGorefiend, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			m_Events.ScheduleEvent(eEvents::EventSurgingShadows,	 8 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventTouchOfDoom,		14 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventCrushingDarkness,	20 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventSharedFate,		26 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventShadowOfDeath,		35 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,			 7 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataGorefiend, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataGorefiend, EncounterState::DONE);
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
				case eEvents::EventSurgingShadows:
				{
					me->CastSpell(me, eSpells::SpellSurgingShadows, false);
					m_Events.ScheduleEvent(eEvents::EventSurgingShadows, 22 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventTouchOfDoom:
				{
					CastOnRandom(eSpells::SpellTouchOfDoom);
					m_Events.ScheduleEvent(eEvents::EventTouchOfDoom, 24 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventCrushingDarkness:
				{
					CastOnRandom(eSpells::SpellCrushingDarkness);
					m_Events.ScheduleEvent(eEvents::EventCrushingDarkness, 25 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventSharedFate:
				{
					CastOnRandom(eSpells::SpellSharedFate);
					m_Events.ScheduleEvent(eEvents::EventSharedFate, 30 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventShadowOfDeath:
				{
					Talk(eTalks::TalkShadow);
					CastOnRandom(eSpells::SpellShadowOfDeath);
					m_Events.ScheduleEvent(eEvents::EventShadowOfDeath, 40 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
		return new boss_gorefiend_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_gorefiend_hfc()
{
	/// Boss
	new boss_gorefiend_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
