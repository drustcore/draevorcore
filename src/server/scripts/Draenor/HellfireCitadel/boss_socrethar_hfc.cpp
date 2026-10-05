///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_socrethar_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Socrethar the Eternal - 92330  (Hellfire Citadel - Bastion of Shadows)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  Bu bir ARAC dovusudur. Oyuncular bir Soulbound Construct'a binip Socrethar'a
///  saldirir; Socrethar yalnizca Construct tarafindan hasar alabilir.
///   - Fel Barrier: Socrethar'i fel enerjisiyle sarar, tum hasari engeller ve
///     interrupt'a baagisik yapar (add'ler temizlenene kadar).
///   - Construct yetenekleri (oyuncu kontrollu): Reverberating Blow, Volatile Fel
///     Orb, Shattering Hand, Apocalypse.
///   - Add'ler: Haunting Souls (Ghastly Fixation -> Virulent Haunt), Voracious
///     Soulstalkers (Eternal Hunger), Dominator. Soul Dispersion / Soul
///     Regeneration construct'i etkiler.
///
/// GOZDEN GECIRME NOTU: Construct arac sistemi ve add dalgalari ayri
/// creature/vehicle/spawn verisi ister. Bu ilk surum Socrethar'in kendi
/// Fel Barrier dongusunu kurar; arac+add çekirdegi test turunda eklenecek.
/// Timer'lar "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Socrethar the Eternal - 92330
class boss_socrethar_hfc : public CreatureScript
{
public:
	boss_socrethar_hfc() : CreatureScript("boss_socrethar_hfc") {}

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
		SpellFelBarrier		= 184053,	/// Fel Barrier (hasar engeli + interrupt baagisikligi)
		SpellReverberating	= 182635	/// Reverberating Blow (construct konisi - referans)
	};

	enum eEvents
	{
		EventFelBarrier	= 1,
		EventBerserk	= 2
	};

	struct boss_socrethar_hfcAI : public BossAI
	{
		boss_socrethar_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataSocrethar)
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
			me->RemoveAura(eSpells::SpellFelBarrier);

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
				m_Instance->SetBossState(eCitadelDatas::DataSocrethar, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			m_Events.ScheduleEvent(eEvents::EventFelBarrier,	20 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,		 8 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataSocrethar, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataSocrethar, EncounterState::DONE);
			}
		}

		void JustSummoned(Creature* p_Summon) override
		{
			summons.Summon(p_Summon);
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
				case eEvents::EventFelBarrier:
				{
					/// Normalde add dalgalari sirasinda devreye girer.
					me->CastSpell(me, eSpells::SpellFelBarrier, false);
					m_Events.ScheduleEvent(eEvents::EventFelBarrier, 45 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
		return new boss_socrethar_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_socrethar_hfc()
{
	/// Boss
	new boss_socrethar_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
