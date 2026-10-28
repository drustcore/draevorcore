////////////////////////////////////////////////////////////////////////////////
//
// Project-Hellscream https://hellscream.org
// Copyright (C) 2018-2020 Project-Hellscream-6.2
// Discord https://discord.gg/CWCF3C9
//
////////////////////////////////////////////////////////////////////////////////

#ifndef CROSS
#ifndef GARRISON_SHIPMENT_MANAGER_HPP_GARRISON
# define GARRISON_SHIPMENT_MANAGER_HPP_GARRISON

#include "Common.h"
#include <mutex>
#include <set>

namespace MS { namespace Garrison
{
    /// Shipment manager class
    class ShipmentManager
    {
        /// Grant access to ACE_Singleton class
        friend class ACE_Singleton<ShipmentManager, ACE_Null_Mutex>;

        private:
            /// Constructor
            ShipmentManager();
            /// Destructor
            ~ShipmentManager();

        public:
            /// Init shipment manager
            void Init();

            /// Get shipment ID for specific building & player
            uint32 GetShipmentIDForBuilding(uint32 p_BuildingID, Player* p_Target, bool p_ForStartWorkOrder = false);

        /// Draevor: shipyard (ship construction)
        public:
            /// A ship that can be ordered at the shipyard foreman
            struct ShipShipment
            {
                uint32      ShipmentID;     ///< CharShipment.db2 ID
                uint32      FollowerID;     ///< GarrFollower.db2 ID of the ship it creates (type 2)
                std::string Name;           ///< Gossip label
            };

            /// Build the ship shipment list from CharShipment / CharShipmentContainer (container building type = shipyard).
            /// Called by Init(); logs what it found so the result can be checked in the server log.
            void InitShipyard();

            /// Ship shipments the given faction (MS::Garrison::FactionIndex) can order
            std::vector<ShipShipment> GetShipShipments(uint32 p_FactionIndex) const;
            /// Ship follower created by a ship shipment, 0 if p_ShipmentID is not a ship shipment
            uint32 GetShipFollowerForShipment(uint32 p_ShipmentID) const;
            /// Is it a ship shipment
            bool IsShipShipment(uint32 p_ShipmentID) const { return GetShipFollowerForShipment(p_ShipmentID) != 0; }

            /// Draevor: creature entries the world DB spawns in a shipyard map (1473 / 1474). Loaded at startup,
            /// .shipyard spawn adds to it. The shipyard sites summon the Fleet Command Table / foreman only when
            /// the world DB has no spawn of them (Garrison.Shipyard.AutoSpawnNPCs).
            bool HasShipyardDbSpawn(uint32 p_MapID, uint32 p_Entry) const;
            void AddShipyardDbSpawn(uint32 p_MapID, uint32 p_Entry);

        private:
            /// Draevor: fill m_ShipyardDbSpawns from the world DB
            void LoadShipyardDbSpawns();

            std::set<std::pair<uint32, uint32>> m_ShipyardDbSpawns;     ///< Map ID, creature entry
            mutable std::mutex m_ShipyardDbSpawnsLock;

        private:
            /// Ship follower (GarrFollower type 2) this spell grants with SPELL_EFFECT_ADD_GARRISON_FOLLOWER, 0 if none
            static uint32 GetShipFollowerFromSpell(uint32 p_SpellID);

            std::vector<ShipShipment> m_ShipShipments;                  ///< All ship shipments, both factions

        private:
            std::map<uint32, uint32> m_ShipmentPerBuildingType;         ///< Shipment ID per building
            std::map<uint32, uint32> m_QuestShipmentPerBuildingType;    ///< Quest shipment ID per building

    };

}   ///< namespace Garrison
}   ///< namespace MS

#define sGarrisonShipmentManager ACE_Singleton<MS::Garrison::ShipmentManager, ACE_Null_Mutex>::instance()

#endif  ///< GARRISON_SHIPMENT_MANAGER_HPP_GARRISON
#endif
