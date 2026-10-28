////////////////////////////////////////////////////////////////////////////////
//
// Project-Hellscream https://hellscream.org
// Copyright (C) 2018-2020 Project-Hellscream-6.2
// Discord https://discord.gg/CWCF3C9
//
////////////////////////////////////////////////////////////////////////////////

#ifndef CROSS
#ifndef GARRISON_NPC_HPP_GARRISON
# define GARRISON_NPC_HPP_GARRISON

#include "ScriptPCH.h"
#include "GarrisonScriptData.hpp"
#include "GarrisonMgr.hpp"
#include "../../../game/AI/ScriptedAI/ScriptedEscortAI.h"
#include "Common.h"
#include "ScriptedCosmeticAI.hpp"
#include "GarrisonNPCAI.hpp"
#include "Vehicle.h"
#include "CombatAI.h"

namespace MS {
	namespace Garrison
	{
		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Sequence initializer function
		using InitSequenceFunction = std::function<void(GarrisonNPCAI*, Creature*)>;

		/// Creature AI
		/// @t_SetupLevel1 : Function pour initializing sequence for level 1 building
		/// @t_SetupLevel2 : Function pour initializing sequence for level 2 building
		/// @t_SetupLevel3 : Function pour initializing sequence for level 3 building
		template<InitSequenceFunction* t_SetupLevel1, InitSequenceFunction* t_SetupLevel2, InitSequenceFunction* t_SetupLevel3>
		struct SimpleSequenceCosmeticScriptAI : public GarrisonNPCAI
		{
			/// Constructor
			SimpleSequenceCosmeticScriptAI(Creature* p_Creature)
				: GarrisonNPCAI(p_Creature)
			{
				SetAIObstacleManagerEnabled(true);
			}

			/// When the building ID is set
			/// @p_BuildingID : Set building ID
			virtual void OnSetBuildingID(uint32 p_BuildingID) override
			{
				m_OnPointReached.clear();

				GarrBuildingEntry const* l_BuildingEntry = sGarrBuildingStore.LookupEntry(p_BuildingID);

				if (!l_BuildingEntry)
					return;

				switch (l_BuildingEntry->Level)
				{
				case 1:
					(*t_SetupLevel1)(this, me);
					break;

				case 2:
					(*t_SetupLevel2)(this, me);
					break;

				case 3:
					(*t_SetupLevel3)(this, me);
					break;

				default:
					break;
				}
			}

		};

		/// Simple sequence cosmetic script, Helper for small cosmetic script
		/// @t_ScriptName  : Script name
		/// @t_SetupLevel1 : Function pour initializing sequence for level 1 building
		/// @t_SetupLevel2 : Function pour initializing sequence for level 2 building
		/// @t_SetupLevel3 : Function pour initializing sequence for level 3 building
		template<const char* t_ScriptName, InitSequenceFunction* t_SetupLevel1, InitSequenceFunction* t_SetupLevel2, InitSequenceFunction* t_SetupLevel3>
		class SimpleSequenceCosmeticScript : public CreatureScript
		{
		public:
			/// Constructor
			SimpleSequenceCosmeticScript()
				: CreatureScript(t_ScriptName)
			{

			}

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const override
			{
				return new SimpleSequenceCosmeticScriptAI<t_SetupLevel1, t_SetupLevel2, t_SetupLevel3>(p_Creature);
			}

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Garrison Ford
		class npc_GarrisonFord : public CreatureScript
		{
		public:
			/// Constructor
			npc_GarrisonFord();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

		};

		/// Proving Grounds arena constants.
		/// Every value below is read from real client data, not invented:
		///   MapID     - data/dbc/Map.dbc record 1148: Directory "ProvingGrounds",
		///               MapNameLang "Proving Grounds", instanceType 5
		///               (MAP_SCENARIO). Terrain present on disk as
		///               data/maps/1148_{24,25}_{30,31}.map (4 tiles).
		///   Entrance* - data/dbc/WorldSafeLocs.dbc row 4544, the only safe
		///               location registered for map 1148. Cross-checked against
		///               Trial Master Rotun's live world spawn on map 870 at
		///               (3748.22, 519.92, 639.77) - the same physical spot,
		///               confirming Blizzard built the instance as a copy at
		///               matching coordinates.
		///   EntranceO - deliberately 0.0f. WorldSafeLocs stores 143.789 in the
		///               facing field, which is not a valid radian orientation;
		///               facing does not affect landing validity, so a known-good
		///               0.0f is used rather than reinterpreting that value.
		///   CreditNpcEnter - creature_template 72319 "Proving Grounds Credit",
		///               the ObjectID of quest 37434's first objective (276186).
		namespace ProvingGrounds
		{
			uint32 const MapID          = 1148;
			float  const EntranceX      = 3756.82f;
			float  const EntranceY      = 521.777f;
			float  const EntranceZ      = 639.692f;
			float  const EntranceO      = 0.0f;
			uint32 const CreditNpcEnter = 72319;

			/// Trial encounter.
			///   TrialMaster      - creature_template 61636 "Trial Master Rotun",
			///                      subname "Proving Grounds Instructor", level 100.
			///                      This is the WoD-level copy (72536 is the level 90
			///                      MoP one). He is the instructor who starts the
			///                      trial, NOT a boss to kill - his template is
			///                      friendly/passive by design.
			///   CriteriaBronze   - ObjectID of quest 37434's second objective
			///                      (quest_template_objective row 276188,
			///                      Type 14 = QUEST_OBJECTIVE_TYPE_CRITERIA_TREE,
			///                      "Complete a Bronze Trial").
			///   WaveEnemy        - DESIGN CHOICE, not Blizzard data. The real
			///                      Proving Grounds wave composition does not exist
			///                      anywhere in this database (the marker creatures
			///                      71222 "Proving Grounds Spawn Point" and 74299
			///                      "Trial Passed" exist as templates but are not
			///                      spawned and carry no wave data). Iron Peon is a
			///                      plain level 100 hostile non-elite Draenor mob,
			///                      picked as a level-appropriate stand-in.
			uint32 const TrialMaster    = 61636;
			uint32 const QuestID        = 37434;
			uint32 const CriteriaBronze = 40589;
			uint32 const WaveEnemy      = 78324;
			uint8  const WaveCount      = 3;
		}

		/// Warmaster Zog (79740) - "Enter the Proving Grounds" gossip option.
		/// Grants credit for quest 37434's first objective only (talk-to credit
		/// against creature 72319 "Proving Grounds Credit", which has no live
		/// spawn anywhere - Blizzard's own data confirms this is meant to be a
		/// scripted credit call, not a real interaction target).
		/// Deliberately does NOT implement OnGossipHello, so the NPC's existing
		/// DB-driven gossip_menu_id (16450) greeting/option text is untouched.
		/// Does NOT satisfy the quest's second objective ("Complete a Bronze
		/// Trial") - that requires an actual Proving Grounds combat scenario
		/// (dedicated arena map, wave spawner, scoring) that does not exist in
		/// this core.
		class npc_warmaster_zog : public CreatureScript
		{
		public:
			/// Constructor
			npc_warmaster_zog();

			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

		};

		/// Trial Master Rotun (61636) - the Proving Grounds instructor standing in
		/// the arena on map 1148. Runs the Bronze trial: waves of enemies, and on
		/// clearing the last one, credit for quest 37434's second objective.
		/// Also provides the way back out (the arena has no other exit).
		class npc_trial_master_rotun : public CreatureScript
		{
		public:
			/// Constructor
			npc_trial_master_rotun();

			/// Called when a player opens a gossip dialog with the creature.
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			/// Called when a player selects a gossip item in the creature's gossip menu.
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;
			/// Called when a CreatureAI object is needed for the creature.
			virtual CreatureAI* GetAI(Creature* p_Creature) const override;

			struct npc_trial_master_rotunAI : public CreatureAI
			{
				/// Constructor
				npc_trial_master_rotunAI(Creature* p_Creature);

				void Reset() override;
				void UpdateAI(uint32 const p_Diff) override;

				/// Begin the trial for the given player.
				void StartTrial(Player* p_Player);
				/// Summon the current wave.
				void SpawnWave();
				/// True once every creature summoned for the current wave is dead/gone.
				bool IsWaveCleared();
				/// Grant the objective credit and reset.
				void FinishTrial();

				uint64 m_PlayerGUID;
				uint8  m_Wave;
				uint32 m_CheckTimer;
				bool   m_Running;
				std::list<uint64> m_WaveGUIDs;
			};
		};

		/// 87518 - 87519 - 80258
		class npc_CallToArms : public CreatureScript
		{
		public:
			/// Constructor
			npc_CallToArms();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			virtual CreatureAI* GetAI(Creature* p_Creature) const override;

			/// AI Script
			struct npc_CallToArmsAI : public CreatureAI
			{
				/// Constructor
				npc_CallToArmsAI(Creature* p_Creature);

				/// On reset
				virtual void Reset() override;
				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;

				Player* m_Owner;
				bool m_Ranged;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Garrison ROPE owner
		class npc_GarrisonCartRope : public CreatureScript
		{
		public:
			/// Constructor
			npc_GarrisonCartRope();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			virtual CreatureAI* GetAI(Creature* p_Creature) const override;

			/// AI Script
			struct npc_GarrisonCartRopeAI : public CreatureAI
			{
				/// Constructor
				npc_GarrisonCartRopeAI(Creature* p_Creature);

				/// On reset
				virtual void Reset() override;
				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;

				bool HasRope;   ///< Has rope
			};

		};

		/// Garrison assistant brightstone
		class npc_AssistantBrightstone : public CreatureScript
		{
		public:
			/// Constructor
			npc_AssistantBrightstone();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

		};

		/// Garrison vindicator maraad
		class npc_VindicatorMaraad : public CreatureScript
		{
		public:
			/// Constructor
			npc_VindicatorMaraad();

			/// Called when a player accepts a quest from the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Quest    : Accepted quest
			virtual bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override;
			/// Called when a player completes a quest with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Quest    : Completed quest
			virtual bool OnQuestComplete(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override;

		};

		/// Garrison shelly hamby
		class npc_ShellyHamby : public CreatureScript
		{
		public:
			/// Constructor
			npc_ShellyHamby();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

		};

		/// Garrison baros alexston
		class npc_BarosAlexsom : public CreatureScript
		{
		public:
			/// Constructor
			npc_BarosAlexsom();

			/// Called when a player accepts a quest from the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Quest    : Accepted quest
			virtual bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override;
			/// Called when a player completes a quest with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Quest    : Completed quest
			virtual bool OnQuestComplete(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override;

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_BarosAlexsomAI : public CreatureAI
			{
				/// Constructor
				npc_BarosAlexsomAI(Creature* p_Creature);

				/// Called at waypoint reached or point movement finished
				/// @p_Type : Movement Type
				/// @p_ID   : Misc ID
				virtual void MovementInform(uint32 p_Type, uint32 p_ID) override;

				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;

				std::queue<std::function<void()>> m_DelayedOperations;  ///< Delayed operations
			};
		};

		/// Lunarfall Laborer
		class npc_LunarfallLaborer : public CreatureScript
		{
		public:
			/// Constructor
			npc_LunarfallLaborer();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			virtual CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_LunarfallLaborerAI : public CreatureAI
			{
				/// Constructor
				npc_LunarfallLaborerAI(Creature* p_Creature);

				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;
				/// Set UInt32 value
				/// @p_ID    : Value ID
				/// @p_Value : Value
				virtual void SetData(uint32 p_ID, uint32 p_Value) override;

			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Garrison shelly hamby
		class npc_Skaggit : public CreatureScript
		{
		public:
			/// Constructor
			npc_Skaggit();

			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

		};

		/// Rokhan
		class npc_Rokhan : public CreatureScript
		{
		public:
			/// Constructor
			npc_Rokhan();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;

		};

		/// Lady sena
		class npc_LadySena : public CreatureScript
		{
		public:
			/// Constructor
			npc_LadySena();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;

		};

		/// Sergeant Grimjaw
		class npc_SergeantGrimjaw : public CreatureScript
		{
		public:
			/// Constructor
			npc_SergeantGrimjaw();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;

		};

		/// Senior Peon II
		class npc_SeniorPeonII : public CreatureScript
		{
		public:
			/// Constructor
			npc_SeniorPeonII();

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const override;

			/// Creature AI
			struct npc_SeniorPeonIIAI : public CreatureAI
			{
				/// Constructor
				npc_SeniorPeonIIAI(Creature* p_Creature);

				/// Called at waypoint reached or point movement finished
				/// @p_Type : Movement Type
				/// @p_ID   : Misc ID
				virtual void MovementInform(uint32 p_Type, uint32 p_ID) override;

				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;

				std::queue<std::function<void()>> m_DelayedOperations;  ///< Delayed operations
			};

		};

		/// Garlowe
		class npc_Gazlowe : public CreatureScript
		{
		public:
			/// Constructor
			npc_Gazlowe();

			/// Called when a player accepts a quest from the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Quest    : Accepted quest
			virtual bool OnQuestAccept(Player* p_Player, Creature* p_Creature, const Quest* p_Quest) override;

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_GazloweAI : public CreatureAI
			{
				/// Constructor
				npc_GazloweAI(Creature* p_Creature);

				/// Called at waypoint reached or point movement finished
				/// @p_Type : Movement Type
				/// @p_ID   : Misc ID
				virtual void MovementInform(uint32 p_Type, uint32 p_ID) override;

				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;

				std::queue<std::function<void()>> m_DelayedOperations;  ///< Delayed operations
			};

		};

		/// Frostwall Peon
		class npc_FrostwallPeon : public CreatureScript
		{
		public:
			/// Constructor
			/// @p_ScriptName : Script name
			npc_FrostwallPeon(const std::string & p_ScriptName);

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_FrostwallPeonAI : public CreatureAI
			{
				/// Constructor
				npc_FrostwallPeonAI(Creature* p_Creature);

				/// Called at waypoint reached or point movement finished
				/// @p_Type : Movement Type
				/// @p_ID   : Misc ID
				virtual void MovementInform(uint32 p_Type, uint32 p_ID) override;

				/// On AI Update
				/// @p_Diff : Time since last update
				virtual void UpdateAI(const uint32 p_Diff) override;
				/// Set UInt32 value
				/// @p_ID    : Value ID
				/// @p_Value : Value
				virtual void SetData(uint32 p_ID, uint32 p_Value) override;

				/// Select a random tree ID
				uint32 SelectRandomTree();

				uint32 m_LastTalkTimer;             ///< Last talk timer
				uint32 m_TalkInterval;              ///< Talk interval
				uint32 m_Phase;                     ///< Current phase ID
				int32 m_ThreeID;                    ///< Current Tree ID

				int32 m_WoodCuttingRemainingTime;   ///< Wood cutting remaining animation time
				int32 m_WoodCuttingCycleCount;      ///< Wood cutting cycle count

				float m_SpawnX;                     ///< Spawn position X
				float m_SpawnY;                     ///< Spawn position Y
				float m_SpawnZ;                     ///< Spawn position Z
				float m_SpawnO;                     ///< Spawn position O

				bool m_BackToSpawnPos;              ///< He is back to spawn position
				bool m_IsDynamicScript;             ///< Is this an dynamic script instance
				bool m_Initialised;                 ///< Script is initialized

				std::queue<std::function<void()>> m_DelayedOperations;  ///< Delayed operations
			};
		};

		/// Atheeru Palestar
		class npc_garrison_atheeru_palestar : public CreatureScript
		{
		public:
			/// Constructor
			npc_garrison_atheeru_palestar();

			enum MiscDatas
			{
				NpcTextID = 92005
			};

			/// Called when a player opens a gossip dialog with the GameObject.
			/// @p_Player     : Source player instance
			/// @p_Creature   : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const override;
		};

		class npc_garrison_atheeru_palestarAI : public GarrisonNPCAI
		{
		public:
			/// Constructor
			npc_garrison_atheeru_palestarAI(Creature* p_Creature);

			virtual void OnSetPlotInstanceID(uint32 p_PlotInstanceID) override;

			void SpawnAssemblies();

			void DoAction(int32 const p_Action) override;

			void OnPlotInstanceUnload() override;
		};

		/// Amperial Construct
		class npc_garrison_amperial_construct : public CreatureScript
		{
		public:
			/// Constructor
			npc_garrison_amperial_construct();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_garrison_amperial_constructAI : public GarrisonNPCAI
			{
				uint64 m_OwnerGuid;
				uint64 m_CheckTimer;

				/// Constructor
				npc_garrison_amperial_constructAI(Creature* p_Creature);

				virtual void OnSpellClick(Unit* p_Clicker) override;

				virtual void PassengerBoarded(Unit* p_Passenger, int8 p_SeatID, bool p_Apply) override;

				virtual void SetGUID(uint64 p_Guid, int32 p_Id) override;

				virtual void UpdateAI(const uint32 p_Diff) override;
			};
		};

		/// Amperial Construct
		class npc_GarrisonStablesCreatures : public CreatureScript
		{
		public:
			/// Constructor
			npc_GarrisonStablesCreatures();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_GarrisonStablesCreaturesAI : public npc_escortAI
			{
				/// Constructor
				npc_GarrisonStablesCreaturesAI(Creature* p_Creature);

				enum eCreaturesEntries
				{
					NpcIcehoof = 86847,
					NpcRocktusk = 86850,
					NpcSilverpelt = 86801,
					NpcMeadowstomper = 86852,
					NpcRiverwallow = 86848,
					NpcSnarler = 86851
				};

				enum CreatureJumps
				{
					MeadowstomperFirstJump = 1,
					MeadowstomperSecondJump,
					MeadowstomperThirdJump,
					SnarlerFirstJump,
					SnarlerSecondJump,
					SnarlerThirdJump,
					SnarlerFourthJump,
					SnarlerFifthJump,
					SnarlerSixthJump,
					SnarlerSeventhJump,
					SilverpeltFirstJump,
					SilverpeltSecondJump
				};

				virtual void Reset() override;

				virtual void SpellHit(Unit* p_Caster, SpellInfo const* p_SpellInfo) override;

				virtual void MovementInform(uint32 p_Type, uint32 p_ID) override;

				virtual void WaypointReached(uint32 p_PointId) override;

				virtual void UpdateAI(uint32 const p_Diff) override;

				void StopEscortEvent(uint32 p_KillCredit, uint32 p_SpellID);
			};
		};

		// Fleet Command Talbe
		class npc_FleetCommandTable : public CreatureScript
		{
		public:
			npc_FleetCommandTable();
			/// Draevor: no shipyard -> say so instead of an empty menu
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;
		};

		/// Draevor: Shipyard Foreman - builds ships through the work order UI (93822 Merreck Vonder, 94789 Rolosh Wavechaser)
		class npc_ShipyardForeman_Garr : public CreatureScript
		{
		public:
			npc_ShipyardForeman_Garr();
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;
		};

		/// Amperial Construct
		class npc_AncientTradingMechanism_Garr : public CreatureScript
		{
		public:
			/// Constructor
			npc_AncientTradingMechanism_Garr();

			bool OnQuestReward(Player* p_Player, Creature* p_Creature, const Quest* p_Quest, uint32 p_Option) override;
		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Followers Script
		class npc_follower_generic_script : public CreatureScript
		{
		public:
			/// Constructor
			npc_follower_generic_script();

			enum eSpells
			{
				SpellSongOfTheAnvil = 176458,
				SpellSolaceOfTheForge = 176644
			};

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;

			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			virtual CreatureAI* GetAI(Creature* p_Creature) const override;

			/// Creature AI
			struct npc_follower_generic_scriptAI : public GarrisonNPCAI
			{
				/// Constructor
				npc_follower_generic_scriptAI(Creature* p_Creature);

				uint32 m_UpdateTimer;
				uint64 m_OwnerGUID;

				virtual void Reset() override;

				virtual void UpdateAI(uint32 const p_Diff) override;

				virtual void SetGUID(uint64 p_Guid, int32 p_Id) override;
			};
		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Fearsome Battle Standard (87594 / 86734)
		class npc_FearsomeBattleStandard : public CreatureScript
		{
		public:
			/// Constructor
			npc_FearsomeBattleStandard();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_FearsomeBattleStandardAI : public GarrisonNPCAI
			{
				/// Constructor
				npc_FearsomeBattleStandardAI(Creature* p_Creature);

				enum eEvents
				{
					EventCheckPlayers = 1
				};

				enum eSpells
				{
					SpellAuraFearsomeBattleStandardPeriodicDmg = 176302
				};

				EventMap m_Events;

				virtual void Reset() override;

				virtual void UpdateAI(uint32 const p_Diff) override;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Inspiring Battle Standard (88277 / 88010)
		class npc_InspiringBattleStandard : public CreatureScript
		{
		public:
			/// Constructor
			npc_InspiringBattleStandard();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_InspiringBattleStandardAI : public GarrisonNPCAI
			{
				/// Constructor
				npc_InspiringBattleStandardAI(Creature* p_Creature);

				enum eEvents
				{
					EventCheckPlayers = 1
				};

				enum eSpells
				{
					SpellAuraInspiringBattleStandardPeriodicDmg = 176252
				};

				EventMap m_Events;

				virtual void Reset() override;

				virtual void UpdateAI(uint32 const p_Diff) override;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		/// Tent (86327, 86333, 86334, 86335, 86336, 86337, 86338, 86339, 86340, 86341, 86342, 86343, 86344, 86345, 86346, 86347, 86348, 86349, 86350, 86351, 86352, 86353, 86354
		class npc_LeatherWorkingTent_Garr : public CreatureScript
		{
		public:
			/// Constructor
			npc_LeatherWorkingTent_Garr();

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_LeatherWorkingTent_GarrAI : public GarrisonNPCAI
			{
				/// Constructor
				npc_LeatherWorkingTent_GarrAI(Creature* p_Creature);

				enum eEvents
				{
					EventCheckPlayers = 1
				};

				enum eSpells
				{
					SpellAuraWellRestedTrackingAura = 172424
				};

				uint64 m_SummonerGuid;
				EventMap m_Events;

				virtual void Reset() override;

				virtual void IsSummonedBy(Unit* p_Summoner) override;

				virtual void UpdateAI(uint32 const p_Diff) override;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		class npc_StablesTrainingMounts_Garr : public CreatureScript
		{
		public:
			/// Constructor
			npc_StablesTrainingMounts_Garr() : CreatureScript("npc_StablesTrainingMounts_Garr")
			{
			}

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_StablesTrainingMounts_GarrAI : public VehicleAI
			{
				/// Constructor
				npc_StablesTrainingMounts_GarrAI(Creature* creature) : VehicleAI(creature)
				{
					m_SummonerGUID = 0;
				}

				enum eSpells
				{
					SpellAuraRideVehicle = 178807,
					SpellAuraBlackClawOfSethe = 174822,
					SpellAuraGarnToothNecklace = 174823
				};

				enum eItems
				{
					ItemGarnToothNecklace = 118470,
					ItemBlackClawOfSethe = 118469
				};

				uint64 m_SummonerGUID;

				virtual void IsSummonedBy(Unit* p_Summoner) override;

				virtual void PassengerBoarded(Unit* p_Passenger, int8 p_SeatID, bool p_Apply) override;

				virtual void JustDied(Unit* p_Killer) override;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		class npc_robot_rooster : public CreatureScript
		{
		public:
			/// Constructor
			npc_robot_rooster() : CreatureScript("npc_StablesTrainpc_robot_roosterningMounts_Garr")
			{
			}

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const;

			/// Creature AI
			struct npc_robot_roosterAI : public ScriptedAI
			{
				/// Constructor
				npc_robot_roosterAI(Creature* creature) : ScriptedAI(creature)
				{
					m_Events.Reset();
				}

				enum eDatas
				{
					EventBerserk = 1,
					EventNitroBoosts = 2,
					SpellBerserk = 168458,
					SpellNitroBoosts = 133022
				};

				EventMap m_Events;

				virtual void EnterCombat(Unit* p_Attacker) override;

				virtual void EnterEvadeMode() override;

				virtual void UpdateAI(uint32 const p_Diff) override;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		class npc_GarrisonWalter : public CreatureScript
		{
		public:
			/// Constructor
			npc_GarrisonWalter() : CreatureScript("npc_GarrisonWalter")
			{
			}

			enum eData
			{
				DataOwnerGUID = 1
			};

			/// Called when a player opens a gossip dialog with the creature.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			virtual bool OnGossipHello(Player* p_Player, Creature* p_Creature) override;

			/// Called when a player selects a gossip item in the creature's gossip menu.
			/// @p_Player   : Source player instance
			/// @p_Creature : Target creature instance
			/// @p_Sender   : Sender menu
			/// @p_Action   : Action
			virtual bool OnGossipSelect(Player* p_Player, Creature* p_Creature, uint32 p_Sender, uint32 p_Action) override;

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const override;

			/// Creature AI
			struct npc_GarrisonWalterAI : public VehicleAI
			{
				/// Constructor
				npc_GarrisonWalterAI(Creature* creature) : VehicleAI(creature)
				{
					m_SummonerGUID = 0;
				}

				uint64 m_SummonerGUID;

				virtual void IsSummonedBy(Unit* p_Summoner) override;

				virtual uint64 GetGUID(int32 p_ID) override;
			};

		};

		//////////////////////////////////////////////////////////////////////////
		//////////////////////////////////////////////////////////////////////////

		class npc_GearshopWorkshopTurret_Garr : public CreatureScript
		{
		public:
			/// Constructor
			npc_GearshopWorkshopTurret_Garr() : CreatureScript("npc_GearshopWorkshopTurret_Garr")
			{
			}

			/// Called when a CreatureAI object is needed for the creature.
			/// @p_Creature : Target creature instance
			CreatureAI* GetAI(Creature* p_Creature) const override;

			/// Creature AI
			struct npc_GearshopWorkshopTurret_GarrAI : public VehicleAI
			{
				/// Constructor
				npc_GearshopWorkshopTurret_GarrAI(Creature* creature) : VehicleAI(creature)
				{
					m_SummonerGUID = 0;
					m_AttackTimer = 0;
				}

				enum eSpells
				{
					SpellTurretFire = 168517
				};

				uint64 m_SummonerGUID;
				uint32 m_AttackTimer;

				virtual void Reset() override;

				virtual void EnterCombat(Unit* p_Attacker) override;

				virtual void IsSummonedBy(Unit* p_Summoner) override;

				virtual void UpdateAI(uint32 const p_Diff) override;
			};

		};

	}   ///< namespace Garrison
}   ///< namespace MS

#endif  ///< GARRISON_NPC_HPP_GARRISON
#endif
