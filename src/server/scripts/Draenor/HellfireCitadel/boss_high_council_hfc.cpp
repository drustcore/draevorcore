///////////////////////////////////////////////////////////////////////////////
///
///  MILLENIUM-STUDIO
///  Copyright 2016 Millenium-studio SARL
///  All Rights Reserved.
///
///////////////////////////////////////////////////////////////////////////////

#include "boss_high_council_hfc.h"
#include "hellfire_citadel.h"

////////////////////////////////////////////////////////////////////////////////
/// Hellfire High Council - 3 uyeli  (Hellfire Citadel - Halls of Blood)
///   Gurtogg Bloodboil (92146), Dia Darkwhisper (92144), Jubei'thos (92142)
///
/// Mekanik (WoWhead WoD 6.2 tooltip verisine gore):
///  Dia Darkwhisper: Void Bolt, Mark of the Necromancer (-> Burden), Void Haze
///                   (muttefik kalkani), Nightmare Visage (donusum + flurry).
///  Jubei'thos:      Fel Blade (firlatilan), Mirror Images (kopyalar), Wicked
///                   Strike (yaricisi oyunculara), Fury (artan hasar).
///  Gurtogg Bloodboil: dogrulanmis spell ID'si bulunamadi -> su an sadece melee
///                   ve encounter koordinasyonu; yetenekleri (Fel Rage, Reap,
///                   Acidic Wound) GOZDEN GECIRME turunda eklenecek.
///
/// Encounter: ucu de olunce DONE olur. Timer'lar "// AYARLA".
////////////////////////////////////////////////////////////////////////////////

/// Ucu de oldu mu? (encounter'i bitirmek icin)
static bool CouncilAllDead(Creature* p_Me)
{
	for (uint8 l_I = 0; l_I < eCitadelDatas::CouncilCount; ++l_I)
	{
		uint32 l_Entry = g_CouncilEntries[l_I];
		if (l_Entry == p_Me->GetEntry())
			continue;

		Creature* l_Other = p_Me->FindNearestCreature(l_Entry, 300.0f, true); // yalnizca canli olanlar
		if (l_Other != nullptr && l_Other->isAlive())
			return false;
	}

	return true;
}

static void CouncilEngage(InstanceScript* p_Instance, Creature* p_Me)
{
	if (p_Instance == nullptr)
		return;

	if (p_Instance->GetBossState(eCitadelDatas::DataCouncil) != EncounterState::IN_PROGRESS)
	{
		p_Instance->SetBossState(eCitadelDatas::DataCouncil, EncounterState::IN_PROGRESS);
		p_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_ENGAGE, p_Me, 1);
	}
}

////////////////////////////////////////////////////////////////////////////////
/// Dia Darkwhisper - 92144
////////////////////////////////////////////////////////////////////////////////
class boss_dia_darkwhisper_hfc : public CreatureScript
{
public:
	boss_dia_darkwhisper_hfc() : CreatureScript("boss_dia_darkwhisper_hfc") {}

	enum eSpells
	{
		SpellVoidBolt			= 184675,	/// Void Bolt
		SpellMarkNecromancer	= 184449,	/// Mark of the Necromancer (-> Burden 189829)
		SpellVoidHaze			= 184473,	/// Void Haze
		SpellNightmareVisage	= 184657	/// Nightmare Visage
	};

	enum eEvents
	{
		EventVoidBolt	= 1,
		EventMark		= 2,
		EventVoidHaze	= 3,
		EventVisage		= 4
	};

	struct boss_dia_darkwhisper_hfcAI : public BossAI
	{
		boss_dia_darkwhisper_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataCouncil)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;

		void Reset() override
		{
			m_Events.Reset();
			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			CouncilEngage(m_Instance, me);
			m_Events.ScheduleEvent(eEvents::EventVoidBolt,	 5 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventMark,		12 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventVoidHaze,	18 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventVisage,	25 * TimeConstants::IN_MILLISECONDS);	// AYARLA
		}

		void JustDied(Player* /*p_Player*/)
		{
			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
				if (CouncilAllDead(me))
					m_Instance->SetBossState(eCitadelDatas::DataCouncil, EncounterState::DONE);
			}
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
				case eEvents::EventVoidBolt:
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
						me->CastSpell(l_Target, eSpells::SpellVoidBolt, false);
					m_Events.ScheduleEvent(eEvents::EventVoidBolt, 8 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				case eEvents::EventMark:
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
						me->CastSpell(l_Target, eSpells::SpellMarkNecromancer, false);
					m_Events.ScheduleEvent(eEvents::EventMark, 22 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				case eEvents::EventVoidHaze:
					me->CastSpell(me, eSpells::SpellVoidHaze, false);
					m_Events.ScheduleEvent(eEvents::EventVoidHaze, 30 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				case eEvents::EventVisage:
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_TOPAGGRO))
						me->CastSpell(l_Target, eSpells::SpellNightmareVisage, false);
					m_Events.ScheduleEvent(eEvents::EventVisage, 28 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				default:
					break;
			}

			DoMeleeAttackIfReady();
		}
	};

	CreatureAI* GetAI(Creature* p_Creature) const override
	{
		return new boss_dia_darkwhisper_hfcAI(p_Creature);
	}
};

////////////////////////////////////////////////////////////////////////////////
/// Jubei'thos - 92142
////////////////////////////////////////////////////////////////////////////////
class boss_jubeithos_hfc : public CreatureScript
{
public:
	boss_jubeithos_hfc() : CreatureScript("boss_jubeithos_hfc") {}

	enum eSpells
	{
		SpellFelBlade		= 183226,	/// Fel Blade
		SpellMirrorImages	= 183885,	/// Mirror Images
		SpellWickedStrike	= 186993,	/// Wicked Strike
		SpellFury			= 184359	/// Fury (artan hasar)
	};

	enum eEvents
	{
		EventFelBlade		= 1,
		EventMirrorImages	= 2,
		EventWickedStrike	= 3
	};

	struct boss_jubeithos_hfcAI : public BossAI
	{
		boss_jubeithos_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataCouncil)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;
		EventMap m_Events;

		void Reset() override
		{
			m_Events.Reset();
			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			CouncilEngage(m_Instance, me);
			m_Events.ScheduleEvent(eEvents::EventFelBlade,		 7 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventWickedStrike,	14 * TimeConstants::IN_MILLISECONDS);	// AYARLA
			m_Events.ScheduleEvent(eEvents::EventMirrorImages,	30 * TimeConstants::IN_MILLISECONDS);	// AYARLA
		}

		void JustDied(Player* /*p_Player*/)
		{
			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
				if (CouncilAllDead(me))
					m_Instance->SetBossState(eCitadelDatas::DataCouncil, EncounterState::DONE);
			}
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
				case eEvents::EventFelBlade:
					if (Unit* l_Target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
						me->CastSpell(l_Target, eSpells::SpellFelBlade, false);
					m_Events.ScheduleEvent(eEvents::EventFelBlade, 16 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				case eEvents::EventWickedStrike:
					me->CastSpell(me, eSpells::SpellWickedStrike, false);
					m_Events.ScheduleEvent(eEvents::EventWickedStrike, 20 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				case eEvents::EventMirrorImages:
					me->CastSpell(me, eSpells::SpellMirrorImages, false);
					m_Events.ScheduleEvent(eEvents::EventMirrorImages, 45 * TimeConstants::IN_MILLISECONDS); // AYARLA
					break;
				default:
					break;
			}

			DoMeleeAttackIfReady();
		}
	};

	CreatureAI* GetAI(Creature* p_Creature) const override
	{
		return new boss_jubeithos_hfcAI(p_Creature);
	}
};

////////////////////////////////////////////////////////////////////////////////
/// Gurtogg Bloodboil - 92146  (dogrulanmis spell yok - melee + koordinasyon)
////////////////////////////////////////////////////////////////////////////////
class boss_gurtogg_bloodboil_hfc : public CreatureScript
{
public:
	boss_gurtogg_bloodboil_hfc() : CreatureScript("boss_gurtogg_bloodboil_hfc") {}

	struct boss_gurtogg_bloodboil_hfcAI : public BossAI
	{
		boss_gurtogg_bloodboil_hfcAI(Creature* p_Creature) : BossAI(p_Creature, eCitadelDatas::DataCouncil)
		{
			m_Instance = p_Creature->GetInstanceScript();
		}

		InstanceScript* m_Instance;

		void Reset() override
		{
			me->SetReactState(ReactStates::REACT_AGGRESSIVE);
			me->RemoveAura(eCitadelSpells::Berserker);
		}

		void EnterCombat(Unit* /*p_Attacker*/) override
		{
			CouncilEngage(m_Instance, me);
		}

		void JustDied(Player* /*p_Player*/)
		{
			if (m_Instance != nullptr)
			{
				m_Instance->SendEncounterUnit(EncounterFrameType::ENCOUNTER_FRAME_DISENGAGE, me);
				if (CouncilAllDead(me))
					m_Instance->SetBossState(eCitadelDatas::DataCouncil, EncounterState::DONE);
			}
		}

		void UpdateAI(uint32 const /*p_Diff*/) override
		{
			if (!UpdateVictim())
				return;

			/// GOZDEN GECIRME: Gurtogg'un yetenekleri (Fel Rage, Reap, Acidic Wound)
			/// dogrulanmis ID bulununca eklenecek. Su an sadece melee.
			DoMeleeAttackIfReady();
		}
	};

	CreatureAI* GetAI(Creature* p_Creature) const override
	{
		return new boss_gurtogg_bloodboil_hfcAI(p_Creature);
	}
};

#ifndef __clang_analyzer__
void AddSC_boss_high_council_hfc()
{
	/// Boss
	new boss_dia_darkwhisper_hfc();
	new boss_jubeithos_hfc();
	new boss_gurtogg_bloodboil_hfc();

	/// Creatures

		/// Cosmetic ones

	/// Spells

		/// Cosmetic ones

	/// AreaTriggers (Spells)

	/// AreaTriggers (Area)
}
#endif
