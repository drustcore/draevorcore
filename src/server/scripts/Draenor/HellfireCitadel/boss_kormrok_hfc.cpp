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
/// NOT: Asagidaki eSpells ID'leri DOLDURULACAK. Hicbiri uydurma degildir;
/// her biri su an 0'dir ve WoWhead'deki gercek WoD (6.2) spell ID'si ile
/// degistirilmelidir. ID'ler girilmeden boss yetenek kullanamaz (0 = spell yok).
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
		/// --- DOLDUR: WoWhead WoD (6.2) spell ID'leri ---
		/// Tank mekanikleri
		SpellPound				= 0,	/// DOLDUR: Pound
		SpellSwat				= 0,	/// DOLDUR: Swat (geri savurma)
		SpellFoulCrush			= 0,	/// DOLDUR: Foul Crush (fel havuzu tank vurusu)
		SpellExplosiveBurst		= 0,	/// DOLDUR: Explosive Burst (ates havuzu tank vurusu)

		/// Raid mekanikleri
		SpellGraspingHands		= 0,	/// DOLDUR: Grasping Hands
		SpellExplosiveRunes		= 0,	/// DOLDUR: Explosive Runes
		SpellFelOutpouring		= 0,	/// DOLDUR: Fel Outpouring
		SpellFelTouch			= 0,	/// DOLDUR: Fel Touch

		/// Hareket
		SpellLeap				= 0,	/// DOLDUR: Leap

		/// Havuz güçlenmeleri (LFR: Energy buff'lari)
		SpellFoulEnergy			= 0,	/// DOLDUR: Foul Energy  (fel / yesil havuz)
		SpellShadowEnergy		= 0,	/// DOLDUR: Shadow Energy (golge / mor havuz)
		SpellExplosiveEnergy	= 0		/// DOLDUR: Explosive Energy (ates / turuncu havuz)
	};

	/// Kormrok her Leap'te bir havuza siçrar ve o havuzun gücünü kazanir.
	enum ePools
	{
		PoolFel			= 0,	///< Foul Energy
		PoolShadow		= 1,	///< Shadow Energy
		PoolFire		= 2,	///< Explosive Energy
		PoolMax			= 3
	};

	enum eEvents
	{
		EventPound			= 1,
		EventGraspingHands	= 2,
		EventExplosiveRunes	= 3,
		EventLeap			= 4,
		EventEmpoweredTank	= 5,
		EventBerserk		= 6
	};

	struct boss_kormrok_hfcAI : public BossAI
	{
		boss_kormrok_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataKormrok)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;
		uint8 m_CurrentPool;

		/// Mevcut havuza karsilik gelen "Energy" güçlenme spell'i
		uint32 GetPoolEnergySpell(uint8 p_Pool) const
		{
			switch (p_Pool)
			{
				case ePools::PoolFel:	return eSpells::SpellFoulEnergy;
				case ePools::PoolShadow:return eSpells::SpellShadowEnergy;
				case ePools::PoolFire:	return eSpells::SpellExplosiveEnergy;
				default:				return 0;
			}
		}

		/// Havuza bagli güçlenmis tank vurusu
		/// NOT: havuz -> yetenek eslemesi oyun ici dogrulanmali.
		uint32 GetPoolTankSpell(uint8 p_Pool) const
		{
			switch (p_Pool)
			{
				case ePools::PoolFel:	return eSpells::SpellFoulCrush;
				case ePools::PoolFire:	return eSpells::SpellExplosiveBurst;
				case ePools::PoolShadow:return eSpells::SpellSwat;
				default:				return 0;
			}
		}

		void ApplyPool(uint8 p_Pool)
		{
			/// Eski güçlenmeyi kaldir
			for (uint8 l_I = 0; l_I < ePools::PoolMax; ++l_I)
				if (uint32 l_Old = GetPoolEnergySpell(l_I))
					me->RemoveAura(l_Old);

			m_CurrentPool = p_Pool;

			if (uint32 l_Energy = GetPoolEnergySpell(p_Pool))
				me->AddAura(l_Energy, me);
		}

		void Reset() override
		{
			m_Events.Reset();
			ClearDelayedOperations();
			summons.DespawnAll();

			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);

			m_CurrentPool = ePools::PoolFel;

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

			/// Baslangic havuzu
			ApplyPool(ePools::PoolFel);

			/// --- Rotasyon zamanlayicilari (AYARLA) ---
			m_Events.ScheduleEvent(eEvents::EventPound,			 8 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventGraspingHands,	15 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventExplosiveRunes,22 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventLeap,			30 * TimeConstants::IN_MILLISECONDS);	// AYARLA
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

		/// 0 ID'li spell'i yok sayan guvenli cast (ID doldurulana kadar crash/spam olmaz)
		void SafeCast(Unit* p_Target, uint32 p_SpellID, bool p_Triggered = false)
		{
			if (p_SpellID == 0 || p_Target == nullptr)
				return;

			me->CastSpell(p_Target, p_SpellID, p_Triggered);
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
					if (Unit* l_Tank = SelectTarget(SELECT_TARGET_TOPAGGRO))
						SafeCast(l_Tank, eSpells::SpellPound);

					m_Events.ScheduleEvent(eEvents::EventPound, 15 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventEmpoweredTank:
				{
					if (Unit* l_Tank = SelectTarget(SELECT_TARGET_TOPAGGRO))
						SafeCast(l_Tank, GetPoolTankSpell(m_CurrentPool));
					break;
				}
				case eEvents::EventGraspingHands:
				{
					/// Grasping Hands: raid uzerinde alan kök/hasar.
					SafeCast(me, eSpells::SpellGraspingHands);
					m_Events.ScheduleEvent(eEvents::EventGraspingHands, 25 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventExplosiveRunes:
				{
					SafeCast(me, eSpells::SpellExplosiveRunes);
					m_Events.ScheduleEvent(eEvents::EventExplosiveRunes, 28 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				}
				case eEvents::EventLeap:
				{
					/// Siradaki havuza geç ve güçlenmeyi uygula.
					Talk(eTalks::TalkLeap);

					uint8 l_Next = (m_CurrentPool + 1) % ePools::PoolMax;
					ApplyPool(l_Next);

					SafeCast(me, eSpells::SpellLeap);

					/// Fel havuzunda Fel Outpouring / Fel Touch tetiklenir.
					if (m_CurrentPool == ePools::PoolFel)
						SafeCast(me, eSpells::SpellFelOutpouring);

					/// Her siçramadan sonra guclenmis tank vurusu
					m_Events.ScheduleEvent(eEvents::EventEmpoweredTank, 3 * TimeConstants::IN_MILLISECONDS); // AYARLA
					m_Events.ScheduleEvent(eEvents::EventLeap, 30 * TimeConstants::IN_MILLISECONDS);         // AYARLA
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
