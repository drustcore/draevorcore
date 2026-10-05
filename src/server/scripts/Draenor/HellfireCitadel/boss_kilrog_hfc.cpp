///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_kilrog_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Kilrogg Deadeye - 90378  (Hellfire Citadel - Halls of Blood)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  - Heart Seeker: rastgele oyuncuya biçak; vuruşta + saniyelik fiziksel hasar,
///    yarasindan Blood Splatter (golge havuzlari) olusur.
///  - Vision of Death: oyunculari "olum ani" vizyonuna tasiyan imza mekanik.
///    Hayatta kalanlar Undying Salvation/Resolve + Cleansing Aura kazanir.
///  - Fel Blood Surge: fel kani Kilrogg'a ulasinca raid'e golge hasari verir ve
///    kendini iyilestirir (normalde add'ler tetikler).
///
/// GOZDEN GECIRME NOTU: Vizyon fazi ve fel-kan add'leri (Hulking Terror,
/// Fel Puddle, Fel Claws, Shred Armor) ayri creature/spawn verisi ister;
/// bu ilk surumde boss'un dogrudan cast'leri var, add/vizyon alt sistemi
/// test turunda eklenecek. Timer'lar "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Kilrogg Deadeye - 90378
class boss_kilrog_hfc : public CreatureScript
{
public:
	boss_kilrog_hfc() : CreatureScript("boss_kilrog_hfc") {}

	enum eTalks
	{
		TalkIntro		= 0,
		TalkAggro		= 1,
		TalkSlay		= 2,
		TalkDeath		= 3,
		TalkWipe		= 4,
		TalkVision		= 5
	};

	enum eSpells
	{
		/// WoWhead WoD (6.2) spell ID'leri (dogrulandi)
		SpellHeartSeeker	= 180372,	/// Heart Seeker (-> Blood Splatter 188852)
		SpellVisionOfDeath	= 182428,	/// Vision of Death (vizyon fazi)
		SpellFelBloodSurge	= 180143	/// Fel Blood Surge (raid hasari + self heal)
	};

	enum eEvents
	{
		EventHeartSeeker	= 1,
		EventVisionOfDeath	= 2,
		EventFelBloodSurge	= 3,
		EventBerserk		= 4
	};

	struct boss_kilrog_hfcAI : public BossAI
	{
		boss_kilrog_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataKilrogg)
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
				m_Instance->SetBossState(eCitadelDatas::DataKilrogg, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			m_Events.ScheduleEvent(eEvents::EventHeartSeeker,	10 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventFelBloodSurge,	18 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventVisionOfDeath,	45 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,		 7 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataKilrogg, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataKilrogg, EncounterState::DONE);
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
				case eEvents::EventHeartSeeker:
				{
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
						me->CastSpell(l_Target, eSpells::SpellHeartSeeker, false);
					m_Events.ScheduleEvent(eEvents::EventHeartSeeker, 20 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventFelBloodSurge:
				{
					/// Normalde fel-kan add'leri Kilrogg'a ulasinca tetiklenir.
					me->CastSpell(me, eSpells::SpellFelBloodSurge, false);
					m_Events.ScheduleEvent(eEvents::EventFelBloodSurge, 25 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventVisionOfDeath:
				{
					Talk(eTalks::TalkVision);
					me->CastSpell(me, eSpells::SpellVisionOfDeath, false);
					m_Events.ScheduleEvent(eEvents::EventVisionOfDeath, 60 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
		return new boss_kilrog_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_kilrog_hfc()
{
	/// Boss
	new boss_kilrog_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
