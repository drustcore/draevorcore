///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_velhari_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Tyrant Velhari - 93439  (Hellfire Citadel - Bastion of Shadows)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore) - 3 fazli:
///  Faz 1 (>%66): Aura of Oppression (hareket edince artan hasar) +
///                Edict of Condemnation (bolunen golge hasari) + Touch of Harm
///                (iyilestirme emme kalkani).
///  Faz 2 (%66-%33): Aura of Contempt (%80 ustu iyilestirilememe) +
///                   Annihilating Strike (koni + yer atesi).
///  Faz 3 (<%33): Font of Corruption + Infernal Tempest (yanma).
///
/// Timer'lar "// AYARLA"; oyun ici test gerekir.
////////////////////////////////////////////////////////////////////////////////

/// Tyrant Velhari - 93439
class boss_velhari_hfc : public CreatureScript
{
public:
	boss_velhari_hfc() : CreatureScript("boss_velhari_hfc") {}

	enum eTalks
	{
		TalkIntro	= 0,
		TalkAggro	= 1,
		TalkSlay	= 2,
		TalkDeath	= 3,
		TalkWipe	= 4,
		TalkPhase2	= 5,
		TalkPhase3	= 6
	};

	enum eSpells
	{
		/// WoWhead WoD (6.2) spell ID'leri (dogrulandi)
		SpellEdictOfCondemnation	= 180128,	/// Edict of Condemnation
		SpellTouchOfHarm			= 180166,	/// Touch of Harm
		SpellAuraOfOppression		= 181718,	/// Aura of Oppression (Faz 1)
		SpellAnnihilatingStrike		= 180260,	/// Annihilating Strike (Faz 2)
		SpellAuraOfContempt			= 179986,	/// Aura of Contempt (Faz 2)
		SpellFontOfCorruption		= 180526,	/// Font of Corruption (Faz 3)
		SpellInfernalTempest		= 180300	/// Infernal Tempest (Faz 3)
	};

	enum ePhases
	{
		Phase1	= 1,
		Phase2	= 2,
		Phase3	= 3
	};

	enum eEvents
	{
		EventEdict				= 1,
		EventTouchOfHarm		= 2,
		EventAnnihilatingStrike	= 3,
		EventFontOfCorruption	= 4,
		EventInfernalTempest	= 5,
		EventBerserk			= 6
	};

	struct boss_velhari_hfcAI : public BossAI
	{
		boss_velhari_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataVelhari)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;
		uint8 m_Phase;

		void RemoveAuras()
		{
			me->RemoveAura(eSpells::SpellAuraOfOppression);
			me->RemoveAura(eSpells::SpellAuraOfContempt);
		}

		void Reset() override
		{
			m_Events.Reset();
			ClearDelayedOperations();
			summons.DespawnAll();

			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);
			RemoveAuras();

			m_Phase = ePhases::Phase1;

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
				m_Instance->SetBossState(eCitadelDatas::DataVelhari, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			/// Faz 1
			me->AddAura(eSpells::SpellAuraOfOppression, me);
			m_Events.ScheduleEvent(eEvents::EventEdict,			 9 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventTouchOfHarm,	15 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,		 7 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataVelhari, EncounterState::IN_PROGRESS);
			}
		}

		void DamageTaken(Unit* /*p_Attacker*/, uint32& /*p_Damage*/, SpellInfo const* /*p_SpellInfo*/) override
		{
			if (m_Phase == ePhases::Phase1 && me->HealthBelowPct(66))
			{
				m_Phase = ePhases::Phase2;
				Talk(eTalks::TalkPhase2);
				RemoveAuras();
				me->AddAura(eSpells::SpellAuraOfContempt, me);
				m_Events.ScheduleEvent(eEvents::EventAnnihilatingStrike, 6 * TimeConstants::IN_MILLISECONDS); // AYARLA
			}
			else if (m_Phase == ePhases::Phase2 && me->HealthBelowPct(33))
			{
				m_Phase = ePhases::Phase3;
				Talk(eTalks::TalkPhase3);
				RemoveAuras();
				m_Events.ScheduleEvent(eEvents::EventFontOfCorruption,	5 * TimeConstants::IN_MILLISECONDS); // AYARLA
				m_Events.ScheduleEvent(eEvents::EventInfernalTempest,	9 * TimeConstants::IN_MILLISECONDS); // AYARLA
			}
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
				case eEvents::EventEdict:
				{
					me->CastSpell(me, eSpells::SpellEdictOfCondemnation, false);
					m_Events.ScheduleEvent(eEvents::EventEdict, 20 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventTouchOfHarm:
				{
					CastOnRandom(eSpells::SpellTouchOfHarm);
					m_Events.ScheduleEvent(eEvents::EventTouchOfHarm, 22 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventAnnihilatingStrike:
				{
					if (Unit* l_Tank = SelectTarget(SELECT_TARGET_TOPAGGRO))
						me->CastSpell(l_Tank, eSpells::SpellAnnihilatingStrike, false);
					m_Events.ScheduleEvent(eEvents::EventAnnihilatingStrike, 15 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventFontOfCorruption:
				{
					me->CastSpell(me, eSpells::SpellFontOfCorruption, false);
					m_Events.ScheduleEvent(eEvents::EventFontOfCorruption, 20 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventInfernalTempest:
				{
					me->CastSpell(me, eSpells::SpellInfernalTempest, false);
					m_Events.ScheduleEvent(eEvents::EventInfernalTempest, 18 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
		return new boss_velhari_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_velhari_hfc()
{
	/// Boss
	new boss_velhari_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
