///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_kormrok_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Kormrok - 90776  (Hellfire Citadel - Hellbreach)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  - Kormrok bir havuza Leap atar ve o havuzun "Energy" gucunu kazanir.
///    Her Energy, ilgili yetenegi 3 kez kullanmasina izin verir:
///      Foul Energy      -> Grasping Hands x3   (fel / yesil havuz)
///      Shadow Energy     -> Fel Outpouring x3  (golge / mor havuz)
///      Explosive Energy  -> Explosive Runes x3 (ates / turuncu havuz)
///    3 kullanimdan sonra baska bir havuza Leap atar (son havuza gitmez).
///  - Pound: havuzdan bagimsiz, tum oyunculara periyodik yer sok dalgasi.
///  - Tank yetenekleri (hepsi Fel Touch +%50 buyulu hasar uygular), havuz
///    temasina gore: Foul Crush (fel) / Swat (golge) / Explosive Burst (ates).
///  - Grasping Hands ve Foul Crush el add'lerini SPELL'in kendisi spawnlar.
///
/// Timer'lar "// AYARLA" ile isaretli; oyun ici teste gore ince ayar gerekir.
////////////////////////////////////////////////////////////////////////////////

/// Kormrok - 90776
class boss_kormrok_hfc : public CreatureScript
{
public:
	boss_kormrok_hfc() : CreatureScript("boss_kormrok_hfc") {}

	enum eTalks
	{
		TalkIntro		= 0,
		TalkAggro		= 1,
		TalkSlay		= 2,
		TalkDeath		= 3,
		TalkWipe		= 4,
		TalkLeap		= 5		///< Yeni havuza siçrama duyurusu
	};

	enum eSpells
	{
		/// WoWhead WoD (6.2) spell ID'leri (dogrulandi)
		/// Baseline
		SpellPound				= 180244,	/// Pound  (yer sok dalgasi)
		SpellLeap				= 180068,	/// Leap   (havuza siçrama)
		SpellFelTouch			= 181321,	/// Fel Touch (+%50 buyulu hasar - tank spell'leri uygular)

		/// Havuz güç buff'lari
		SpellFoulEnergy			= 189199,	/// Foul Energy      -> Grasping Hands x3
		SpellShadowEnergy		= 189197,	/// Shadow Energy     -> Fel Outpouring x3
		SpellExplosiveEnergy	= 189198,	/// Explosive Energy  -> Explosive Runes x3

		/// Havuz raid yetenekleri
		SpellGraspingHands		= 181299,	/// Grasping Hands (fel havuz)
		SpellFelOutpouring		= 181292,	/// Fel Outpouring (golge havuz)
		SpellExplosiveRunes		= 181296,	/// Explosive Runes (ates havuz)

		/// Havuz tank yetenekleri (Fel Touch uygular)
		SpellFoulCrush			= 181307,	/// Foul Crush (fel havuz)
		SpellSwat				= 181305,	/// Swat (golge havuz)
		SpellExplosiveBurst		= 181306	/// Explosive Burst (ates havuz)
	};

	enum ePools
	{
		PoolFel			= 0,	///< Foul Energy    / Grasping Hands / Foul Crush
		PoolShadow		= 1,	///< Shadow Energy   / Fel Outpouring / Swat
		PoolExplosive	= 2,	///< Explosive Energy/ Explosive Runes / Explosive Burst
		PoolMax			= 3,
		PoolNone		= 255
	};

	enum eEvents
	{
		EventPound			= 1,
		EventLeap			= 2,
		EventPoolAbility	= 3,
		EventTankAbility	= 4,
		EventBerserk		= 5
	};

	/// Her havuza bagli spell seti
	struct PoolInfo
	{
		uint32 Energy;
		uint32 RaidAbility;
		uint32 TankAbility;
	};

	static PoolInfo const& GetPoolInfo(uint8 p_Pool)
	{
		static PoolInfo const s_Pools[ePools::PoolMax] =
		{
			{ eSpells::SpellFoulEnergy,		eSpells::SpellGraspingHands,	eSpells::SpellFoulCrush		}, // PoolFel
			{ eSpells::SpellShadowEnergy,	eSpells::SpellFelOutpouring,	eSpells::SpellSwat			}, // PoolShadow
			{ eSpells::SpellExplosiveEnergy,eSpells::SpellExplosiveRunes,	eSpells::SpellExplosiveBurst}  // PoolExplosive
		};

		return s_Pools[p_Pool % ePools::PoolMax];
	}

	struct boss_kormrok_hfcAI : public BossAI
	{
		boss_kormrok_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataKormrok)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;

		uint8 m_CurrentPool;
		uint8 m_LastPool;
		uint8 m_PoolCastsLeft;

		void RemoveAllEnergies()
		{
			me->RemoveAura(eSpells::SpellFoulEnergy);
			me->RemoveAura(eSpells::SpellShadowEnergy);
			me->RemoveAura(eSpells::SpellExplosiveEnergy);
		}

		void Reset() override
		{
			m_Events.Reset();
			ClearDelayedOperations();
			summons.DespawnAll();

			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);
			RemoveAllEnergies();

			m_CurrentPool		= ePools::PoolNone;
			m_LastPool			= ePools::PoolNone;
			m_PoolCastsLeft		= 0;

			_Reset();

			if (m_Instance != nullptr)
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
		}

		void KilledUnit(Unit* p_Who) override
		{
			if (p_Who == nullptr || !p_Who->IsPlayer())
				return;

			Talk(eTalks::TalkSlay);
		}

		void JustReachedHome() override
		{
			Talk(eTalks::TalkWipe);

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
				m_Instance->SetBossState(eCitadelDatas::DataKormrok, EncounterState::FAIL);
			}
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			_EnterCombat();

			Talk(eTalks::TalkAggro);

			/// Pound ve tank yetenegi havuzdan bagimsiz periyodik calisir.
			m_Events.ScheduleEvent(eEvents::EventPound,			10 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventTankAbility,	18 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			/// Ilk Leap: dove ilk havuza siçrar.
			m_Events.ScheduleEvent(eEvents::EventLeap,			 5 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventBerserk,		10 * TimeConstants::MINUTE * TimeConstants::IN_MILLISECONDS); // AYARLA

			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, me, 1);
				m_Instance->SetBossState(eCitadelDatas::DataKormrok, EncounterState::IN_PROGRESS);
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
				m_Instance->SetBossState(eCitadelDatas::DataKormrok, EncounterState::DONE);
			}
		}

		void JustSummoned(Creature* p_Summon) override
		{
			summons.Summon(p_Summon);
		}

		/// Yeni bir havuza siçra: son havuza gitme, enerjiyi uygula, 3 kullanim ver.
		void DoLeapToNewPool()
		{
			RemoveAllEnergies();

			uint8 l_Next = m_CurrentPool;
			/// Son girilen havuzdan farkli bir havuz seç.
			while (l_Next == m_CurrentPool || l_Next == m_LastPool)
				l_Next = urand(0, ePools::PoolMax - 1);

			m_LastPool		= m_CurrentPool;
			m_CurrentPool	= l_Next;
			m_PoolCastsLeft	= 3;

			Talk(eTalks::TalkLeap);
			me->CastSpell(me, eSpells::SpellLeap, false);

			PoolInfo const& l_Info = GetPoolInfo(m_CurrentPool);
			me->AddAura(l_Info.Energy, me);

			/// Siçramadan sonra havuz yetenegini kullanmaya basla.
			m_Events.ScheduleEvent(eEvents::EventPoolAbility, 3 * TimeConstants::IN_MILLISECONDS); // AYARLA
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
				case eEvents::EventPound:
				{
					me->CastSpell(me, eSpells::SpellPound, false);
					m_Events.ScheduleEvent(eEvents::EventPound, 20 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventTankAbility:
				{
					/// Mevcut havuzun tank yetenegi (Fel Touch uygular).
					if (m_CurrentPool < ePools::PoolMax)
					{
						if (Unit* l_Tank = SelectTarget(SELECT_TARGET_TOPAGGRO))
							me->CastSpell(l_Tank, GetPoolInfo(m_CurrentPool).TankAbility, false);
					}

					m_Events.ScheduleEvent(eEvents::EventTankAbility, 25 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventLeap:
				{
					DoLeapToNewPool();
					break;
				}
				case eEvents::EventPoolAbility:
				{
					if (m_CurrentPool < ePools::PoolMax && m_PoolCastsLeft > 0)
					{
						me->CastSpell(me, GetPoolInfo(m_CurrentPool).RaidAbility, false);
						--m_PoolCastsLeft;

						if (m_PoolCastsLeft > 0)
							m_Events.ScheduleEvent(eEvents::EventPoolAbility, 8 * TimeConstants::IN_MILLISECONDS); // AYARLA
						else
							/// 3 kullanim bitti -> yeni havuza siçra.
							m_Events.ScheduleEvent(eEvents::EventLeap, 6 * TimeConstants::IN_MILLISECONDS); // AYARLA
					}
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
		return new boss_kormrok_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_kormrok_hfc()
{
	/// Boss
	new boss_kormrok_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
