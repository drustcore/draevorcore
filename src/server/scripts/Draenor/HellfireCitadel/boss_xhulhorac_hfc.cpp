///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_xhulhorac_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Xhul'horac - 93068  (Hellfire Citadel - Destructor's Rise)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  - Void Strike / Fel Strike: mevcut hedefe sira ile Golge / Ates vurusu.
///  - Felblaze Flurry: ates darbeleri serisi (artan hasar).
///  - Fel Orb: dokununca emilen fel ates kuresi.
///  - Withering Gaze: bir oyuncuya sabitlenen golge hasari.
///  - Chaotic Felblaze: yayilarak buyuyen fel ates alani.
///  - Volatile Voidstep: en yakin oyuncuya isinlanip golge hasari.
///  - Shadowfel Phasing: portallardan enerji alip Fel/Void yetenekleri arasinda geçis.
///
/// GOZDEN GECIRME NOTU: Fel/Void portallari, oradan gelen add'ler (Akkelion dahil)
/// ve Empowered Chains of Fel (Akkelion olunce) ayri spawn verisi ister; bu surum
/// boss'un dogrudan cast'lerini kurar. Timer'lar "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Xhul'horac - 93068
class boss_xhulhorac_hfc : public CreatureScript
{
public:
	boss_xhulhorac_hfc() : CreatureScript("boss_xhulhorac_hfc") {}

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
		SpellVoidStrike			= 186292,	/// Void Strike (tank, golge)
		SpellFelStrike			= 186271,	/// Fel Strike (tank, ates)
		SpellFelblazeFlurry		= 186453,	/// Felblaze Flurry
		SpellFelOrb				= 186532,	/// Fel Orb
		SpellWitheringGaze		= 186785,	/// Withering Gaze
		SpellChaoticFelblaze	= 185518,	/// Chaotic Felblaze
		SpellVolatileVoidstep	= 188939	/// Volatile Voidstep
	};

	enum eEvents
	{
		EventStrike			= 1,	///< Void/Fel sira ile
		EventWitheringGaze	= 2,
		EventFelOrb			= 3,
		EventChaoticFelblaze= 4,
		EventVoidstep		= 5,
		EventFlurry			= 6,
		EventBerserk		= 7
	};

	struct boss_xhulhorac_hfcAI : public BossAI
	{
		boss_xhulhorac_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataXhulhorac)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;
		bool m_VoidNext;

		void Reset() override
		{
			m_Events.Reset();
			ClearDelayedOperations();
			summons.DespawnAll();

			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);
			m_VoidNext = true;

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
				m_Instance->SetBossState(eCitadelDatas::DataXhulhorac, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			m_Events.ScheduleEvent(eEvents::EventStrike,			 6 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventWitheringGaze,		11 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventFelOrb,			16 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventChaoticFelblaze,	22 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventVoidstep,			28 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventFlurry,			34 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,			 8 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataXhulhorac, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataXhulhorac, EncounterState::DONE);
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
				case eEvents::EventStrike:
				{
					if (Unit* l_Tank = SelectTarget(SELECT_TARGET_TOPAGGRO))
						me->CastSpell(l_Tank, m_VoidNext ? eSpells::SpellVoidStrike : eSpells::SpellFelStrike, false);
					m_VoidNext = !m_VoidNext;
					m_Events.ScheduleEvent(eEvents::EventStrike, 10 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventWitheringGaze:
				{
					CastOnRandom(eSpells::SpellWitheringGaze);
					m_Events.ScheduleEvent(eEvents::EventWitheringGaze, 24 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventFelOrb:
				{
					me->CastSpell(me, eSpells::SpellFelOrb, false);
					m_Events.ScheduleEvent(eEvents::EventFelOrb, 23 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventChaoticFelblaze:
				{
					CastOnRandom(eSpells::SpellChaoticFelblaze);
					m_Events.ScheduleEvent(eEvents::EventChaoticFelblaze, 26 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventVoidstep:
				{
					CastOnRandom(eSpells::SpellVolatileVoidstep);
					m_Events.ScheduleEvent(eEvents::EventVoidstep, 27 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventFlurry:
				{
					if (Unit* l_Tank = SelectTarget(SELECT_TARGET_TOPAGGRO))
						me->CastSpell(l_Tank, eSpells::SpellFelblazeFlurry, false);
					m_Events.ScheduleEvent(eEvents::EventFlurry, 30 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
		return new boss_xhulhorac_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_xhulhorac_hfc()
{
	/// Boss
	new boss_xhulhorac_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
