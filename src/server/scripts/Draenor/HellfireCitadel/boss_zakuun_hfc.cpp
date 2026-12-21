///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_zakuun_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Fel Lord Zakuun - 89890  (Hellfire Citadel - Destructor's Rise)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  - Cavitation: baltayi savurup rastgele dusmanlara Wake of Destruction yollar.
///  - Seed of Destruction: 5 hedef seçer, 5 sn sonra 8 Wake yayarlar.
///  - Rumbling Fissure: yerde fel yarigi açar; içinde durulmazsa kalir, durulursa
///    Latent Energy verir ve Fel Crystal çikar.
///  - Befouled: hedefe konan iyilestirme-emme debuff'i; yeterince emilince
///    Foul Explosion patlar.
///  - Enrage (berserk sonu): Fel Explosions + Heavily Armed.
///
/// Fel Crystal / Wake / Foul Explosion gibi alt etkileri spell'lerin kendisi
/// olusturur. Timer'lar "// AYARLA" ile isaretli; oyun ici test gerekir.
////////////////////////////////////////////////////////////////////////////////

/// Fel Lord Zakuun - 89890
class boss_zakuun_hfc : public CreatureScript
{
public:
	boss_zakuun_hfc() : CreatureScript("boss_zakuun_hfc") {}

	enum eTalks
	{
		TalkIntro		= 0,
		TalkAggro		= 1,
		TalkSlay		= 2,
		TalkDeath		= 3,
		TalkWipe		= 4,
		TalkEnrage		= 5
	};

	enum eSpells
	{
		/// WoWhead WoD (6.2) spell ID'leri (dogrulandi)
		SpellRumblingFissure	= 179582,	/// Rumbling Fissure (-> Fel Crystal / Latent Energy)
		SpellCavitation			= 189009,	/// Cavitation (rastgele Wake of Destruction)
		SpellSeedOfDestruction	= 181508,	/// Seed of Destruction (5 hedef, 8 Wake)
		SpellBefouled			= 179711,	/// Befouled (iyilestirme emme -> Foul Explosion)
		SpellEnrage				= 179681,	/// Enrage (Fel Explosions)
		SpellHeavilyArmed		= 179671	/// Heavily Armed (Enrage ile birlikte)
	};

	enum eEvents
	{
		EventCavitation			= 1,
		EventSeedOfDestruction	= 2,
		EventRumblingFissure	= 3,
		EventBefouled			= 4,
		EventBerserk			= 5
	};

	struct boss_zakuun_hfcAI : public BossAI
	{
		boss_zakuun_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataZakuun)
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
			me->RemoveAura(eSpells::SpellEnrage);
			me->RemoveAura(eSpells::SpellHeavilyArmed);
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
				m_Instance->SetBossState(eCitadelDatas::DataZakuun, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			m_Events.ScheduleEvent(eEvents::EventCavitation,			12 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventSeedOfDestruction,		20 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventRumblingFissure,		 8 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBefouled,				16 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,				 6 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataZakuun, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataZakuun, EncounterState::DONE);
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
				case eEvents::EventCavitation:
				{
					me->CastSpell(me, eSpells::SpellCavitation, false);
					m_Events.ScheduleEvent(eEvents::EventCavitation, 18 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventSeedOfDestruction:
				{
					me->CastSpell(me, eSpells::SpellSeedOfDestruction, false);
					m_Events.ScheduleEvent(eEvents::EventSeedOfDestruction, 30 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventRumblingFissure:
				{
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
						me->CastSpell(l_Target, eSpells::SpellRumblingFissure, false);
					m_Events.ScheduleEvent(eEvents::EventRumblingFissure, 22 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventBefouled:
				{
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
						me->CastSpell(l_Target, eSpells::SpellBefouled, false);
					m_Events.ScheduleEvent(eEvents::EventBefouled, 24 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventBerserk:
				{
					Talk(eTalks::TalkEnrage);
					me->CastSpell(me, eSpells::SpellEnrage, true);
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
		return new boss_zakuun_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_zakuun_hfc()
{
	/// Boss
	new boss_zakuun_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
