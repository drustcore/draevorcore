///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_hellfire_assault_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Hellfire Assault - Siegemaster Mar'tak 95068  (Hellfire Citadel - Hellbreach)
///
/// Bu bir KUSATMA / DALGA olayidir (tek boss degil):
///  - Oyuncular Hellfire Cannon'lari savunur/yok eder; Siegemaster Mar'tak
///    dusman dalgalarini yonetir.
///  - Dalga/add yetenekleri (WoWhead WoD 6.2):
///      Incinerate 181155, Metamorphosis 181968, Artillery Blast 180082,
///      Bore 180022, Inspiring Presence 185090, Boom 186750,
///      Call to Arms! 185025, Corruption Nova 187638, Cower! 190739,
///      Cannonball 184168 (Felfire Demolisher / Transporter / Crusher add'leri).
///
/// GOZDEN GECIRME NOTU: dalga spawn'lari, Hellfire Cannon'lar ve Felfire
/// araçlari ayri creature/gameobject/spawn verisi ister. Bu ilk surum
/// Mar'tak'in encounter akisini (engage/disengage/state) + Inspiring Presence
/// aurasini kurar; dalga/top çekirdegi test turunda eklenecek. Timer "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Siegemaster Mar'tak - 95068
class boss_hellfire_assault_hfc : public CreatureScript
{
public:
	boss_hellfire_assault_hfc() : CreatureScript("boss_hellfire_assault_hfc") {}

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
		SpellInspiringPresence	= 185090,	/// Inspiring Presence (hasar artisi aurasi)
		SpellArtilleryBlast		= 180082,	/// Artillery Blast
		SpellCorruptionNova		= 187638	/// Corruption Nova
	};

	enum eEvents
	{
		EventArtillery		= 1,
		EventCorruptionNova	= 2,
		EventBerserk		= 3
	};

	struct boss_hellfire_assault_hfcAI : public BossAI
	{
		boss_hellfire_assault_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataMartak)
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
				m_Instance->SetBossState(eCitadelDatas::DataMartak, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();
			Talk(eTalks::TalkAggro);

			me->AddAura(eSpells::SpellInspiringPresence, me);
			m_Events.ScheduleEvent(eEvents::EventArtillery,		15 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventCorruptionNova,	20 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,		10 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataMartak, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataMartak, EncounterState::DONE);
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
				case eEvents::EventArtillery:
				{
					me->CastSpell(me, eSpells::SpellArtilleryBlast, false);
					m_Events.ScheduleEvent(eEvents::EventArtillery, 25 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventCorruptionNova:
				{
					me->CastSpell(me, eSpells::SpellCorruptionNova, false);
					m_Events.ScheduleEvent(eEvents::EventCorruptionNova, 22 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
		return new boss_hellfire_assault_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_hellfire_assault_hfc()
{
	/// Boss
	new boss_hellfire_assault_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
