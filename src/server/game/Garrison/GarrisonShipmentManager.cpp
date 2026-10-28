////////////////////////////////////////////////////////////////////////////////
//
// Project-Hellscream https://hellscream.org
// Copyright (C) 2018-2020 Project-Hellscream-6.2
// Discord https://discord.gg/CWCF3C9
//
////////////////////////////////////////////////////////////////////////////////

#ifndef CROSS
#include "Common.h"
#include "GarrisonMgr.hpp"
#include "GarrisonShipmentManager.hpp"
#include "Player.h"
#include "DatabaseEnv.h"
#include "ObjectMgr.h"
#include "ObjectAccessor.h"
#include "SpellMgr.h"
#include "SpellInfo.h"

namespace MS { namespace Garrison
{
    /// Constructor
    ShipmentManager::ShipmentManager()
    {

    }

    /// Destructor
    ShipmentManager::~ShipmentManager()
    {

    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// Init shipment manager
    void ShipmentManager::Init()
    {
        std::map<uint32, std::set<uint32>> l_ShipmentPerBuildingType;

        for (uint32 l_I = 0; l_I < sCharShipmentStore.GetNumRows(); ++l_I)
        {
            CharShipmentEntry const* l_Entry = sCharShipmentStore.LookupEntry(l_I);

            if (!l_Entry || l_Entry->Flags & CharShipmentFlags::Quest || l_Entry->Flags & CharShipmentFlags::Internal)
                continue;

            /// Blizzard debug
            if (l_Entry->SpellID == 156944)
                continue;

            CharShipmentContainerEntry const* l_ContainerEntry = sCharShipmentContainerStore.LookupEntry(l_Entry->ShipmentContainerID);

            if (!l_ContainerEntry || (std::string(l_ContainerEntry->Name->Get(sWorld->GetDefaultDbcLocale())).empty() && std::string(l_ContainerEntry->Description->Get(sWorld->GetDefaultDbcLocale())).empty()))
                continue;

            l_ShipmentPerBuildingType[l_ContainerEntry->BuildingType].emplace(l_Entry->ID);
        }

        for (auto l_Pair : l_ShipmentPerBuildingType)
        {
            if (l_Pair.second.size() == 1)
                m_ShipmentPerBuildingType[l_Pair.first] = *l_Pair.second.begin();
            else if (l_Pair.second.size() > 1)
            {
                std::vector<uint32> l_Candidates;
                std::copy(l_Pair.second.begin(), l_Pair.second.end(), std::back_inserter(l_Candidates));

                /// @TODO Some conflict can appear if queue contains more than 1 ID Range
                ///auto l_Seed = std::chrono::system_clock::now().time_since_epoch().count();
                ///std::shuffle(l_Candidates.begin(), l_Candidates.end(), std::default_random_engine(l_Seed));

                m_ShipmentPerBuildingType[l_Pair.first] = l_Candidates.at(0);
            }
        }

        for (uint32 l_I = 0; l_I < sCharShipmentStore.GetNumRows(); ++l_I)
        {
            CharShipmentEntry const* l_Entry = sCharShipmentStore.LookupEntry(l_I);

            if (!l_Entry || l_Entry->Flags != CharShipmentFlags::Quest)
                continue;

            /// Blizzard debug
            if (l_Entry->SpellID == 156944)
                continue;

            CharShipmentContainerEntry const* l_ContainerEntry = sCharShipmentContainerStore.LookupEntry(l_Entry->ShipmentContainerID);

            if (!l_ContainerEntry || (std::string(l_ContainerEntry->Name->Get(sWorld->GetDefaultDbcLocale())).empty() && std::string(l_ContainerEntry->Description->Get(sWorld->GetDefaultDbcLocale())).empty()))
                continue;

            /// Some conflict can appear if queue contains more than 1 ID Range
            if (m_QuestShipmentPerBuildingType[l_ContainerEntry->BuildingType] != 0)
                continue;

            m_QuestShipmentPerBuildingType[l_ContainerEntry->BuildingType] = l_Entry->ID;
        }

        InitShipyard();
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// Get shipment ID for specific building & player
    uint32 ShipmentManager::GetShipmentIDForBuilding(uint32 p_BuildingID, Player* p_Target, bool p_ForStartWorkOrder)
    {
        uint32 l_BuildingType = 0;

        const GarrBuildingEntry* l_Entry = sGarrBuildingStore.LookupEntry(p_BuildingID);

        if (!l_Entry)
        {
            TC_LOG_ERROR("server.worldserver", "MS::Garrison::ShipmentManager::GetShipmentIDForBuilding() Building ID invalid");
            return 0;
        }

        l_BuildingType = l_Entry->Type;

        if (l_BuildingType == Building::Type::TradingPost)
            return p_Target->GetCharacterWorldStateValue(GarrisonTradingPostDailyRandomShipment);
        else if (!p_ForStartWorkOrder)
            return m_ShipmentPerBuildingType[l_BuildingType];
        else
        {
            const CharShipmentEntry* l_ShipmentEntry = sCharShipmentStore.LookupEntry(m_QuestShipmentPerBuildingType[l_BuildingType]);

            if (!l_ShipmentEntry)
                return m_ShipmentPerBuildingType[l_BuildingType];

            uint32 l_QuestItem = l_ShipmentEntry->ResultItemID;

            std::vector<GarrisonWorkOrder> l_WorkOrders = p_Target->GetGarrison()->GetWorkOrders();

            for (auto l_QuestPair : sObjectMgr->QuestForItem[l_QuestItem])
            {
                if (p_Target->HasQuest(l_QuestPair.first))
                {
                    Quest const* l_Quest = sObjectMgr->GetQuestTemplate(l_QuestPair.first);

                    if (!l_Quest)
                        continue;

                    if (l_Quest->GetQuestObjectiveXIndex(l_QuestPair.second))
                    {
                        QuestObjective const* l_Objective = l_Quest->GetQuestObjectiveXIndex(l_QuestPair.second);

                        uint32 l_Count = (uint32)std::count_if(l_WorkOrders.begin(), l_WorkOrders.end(), [this, l_BuildingType](const GarrisonWorkOrder & p_Order) -> bool
                        {
                            return p_Order.ShipmentID == m_QuestShipmentPerBuildingType[l_BuildingType];
                        });

                        if (l_Objective->ObjectID == l_QuestItem && !p_Target->HasItemCount(l_QuestItem, 1, false) && !l_Count) ///< Comparison of integers of different signs: 'const uint32' (aka 'const unsigned int') and 'const int32' (aka 'const int')
                            return m_QuestShipmentPerBuildingType[l_BuildingType];
                    }
                }
            }

            return m_ShipmentPerBuildingType[l_BuildingType];
        }
    }

    //////////////////////////////////////////////////////////////////////////
    /// Draevor: shipyard
    //////////////////////////////////////////////////////////////////////////

    /// Ship follower (GarrFollower type 2) a spell grants with SPELL_EFFECT_ADD_GARRISON_FOLLOWER, 0 if none
    uint32 ShipmentManager::GetShipFollowerFromSpell(uint32 p_SpellID)
    {
        if (!p_SpellID)
            return 0;

        SpellInfo const* l_SpellInfo = sSpellMgr->GetSpellInfo(p_SpellID);

        if (!l_SpellInfo)
            return 0;

        for (uint8 l_I = 0; l_I < l_SpellInfo->EffectCount && l_I < SpellEffIndex::MAX_EFFECTS; ++l_I)
        {
            if (l_SpellInfo->Effects[l_I].Effect != SPELL_EFFECT_ADD_GARRISON_FOLLOWER)
                continue;

            GarrFollowerEntry const* l_Follower = sGarrFollowerStore.LookupEntry(l_SpellInfo->Effects[l_I].MiscValue);

            if (l_Follower && l_Follower->Type == FollowerType::Ship)
                return l_Follower->ID;
        }

        return 0;
    }

    /// Build the ship shipment list. The 6.2 DB2 layout of CharShipment is only partly known here (two unnamed
    /// columns), so the ship a shipment builds is resolved from whichever source holds a ship follower:
    /// column 2 or 7 used as a GarrFollower ID, the shipment spell or column 7 used as a spell with
    /// SPELL_EFFECT_ADD_GARRISON_FOLLOWER, or the result item's spells.
    void ShipmentManager::InitShipyard()
    {
        m_ShipShipments.clear();

        uint32 l_ContainerCount = 0;

        for (uint32 l_I = 0; l_I < sCharShipmentStore.GetNumRows(); ++l_I)
        {
            CharShipmentEntry const* l_Entry = sCharShipmentStore.LookupEntry(l_I);

            if (!l_Entry)
                continue;

            CharShipmentContainerEntry const* l_Container = sCharShipmentContainerStore.LookupEntry(l_Entry->ShipmentContainerID);

            if (!l_Container)
                continue;

            /// Shipyard containers: building type 9, or one of the ship containers known from the 6.2 data
            bool l_IsShipContainer = l_Container->BuildingType == Globals::ShipyardBuildingType;

            switch (l_Container->ID)
            {
                case ShipmentContainer::ShipmentShipDestroyer:
                case ShipmentContainer::ShipmentShipSubmarine:
                case ShipmentContainer::ShipmentShipBattleship:
                case ShipmentContainer::ShipmentShipTransport:
                case ShipmentContainer::ShipmentShipCarrier:
                case ShipmentContainer::ShipmentShipTransportUnk:
                case ShipmentContainer::ShipmentShipSubmarineUnk:
                case ShipmentContainer::ShipmentShipBattleshipUnk:
                case ShipmentContainer::ShipmentShipDestroyerUnk:
                case ShipmentContainer::ShipmentShipDestroyerUnk2:
                case ShipmentContainer::ShipmentShipDestroyerUnk3:
                case ShipmentContainer::ShipmentShipDestroyerUnk4:
                case ShipmentContainer::ShipmentShipDestroyerUnk5:
                    l_IsShipContainer = true;
                    break;
                default:
                    break;
            }

            if (!l_IsShipContainer)
                continue;

            ++l_ContainerCount;

            auto l_IsShipFollower = [](uint32 p_ID) -> bool
            {
                GarrFollowerEntry const* l_Follower = p_ID ? sGarrFollowerStore.LookupEntry(p_ID) : nullptr;
                return l_Follower && l_Follower->Type == FollowerType::Ship;
            };

            uint32 l_FollowerID = 0;
            char const* l_Source = "";

            if (l_IsShipFollower(l_Entry->Unk1))
            {
                l_FollowerID = l_Entry->Unk1;
                l_Source = "column 2";
            }
            else if (l_IsShipFollower(l_Entry->Unk7))
            {
                l_FollowerID = l_Entry->Unk7;
                l_Source = "column 7";
            }
            else if (uint32 l_ID = GetShipFollowerFromSpell(l_Entry->SpellID))
            {
                l_FollowerID = l_ID;
                l_Source = "shipment spell";
            }
            else if (uint32 l_ID = GetShipFollowerFromSpell(l_Entry->Unk7))
            {
                l_FollowerID = l_ID;
                l_Source = "column 7 spell";
            }
            else if (ItemTemplate const* l_Item = sObjectMgr->GetItemTemplate(l_Entry->ResultItemID))
            {
                for (uint8 l_S = 0; l_S < MAX_ITEM_PROTO_SPELLS && !l_FollowerID; ++l_S)
                {
                    if (uint32 l_ID = GetShipFollowerFromSpell(l_Item->Spells[l_S].SpellId))
                    {
                        l_FollowerID = l_ID;
                        l_Source = "result item";
                    }
                }
            }

            if (!l_FollowerID)
            {
                TC_LOG_ERROR("server.loading", "Garrison shipyard: CharShipment %u (container %u, spell %u, item %u, col2 %u, col7 %u, flags %u) builds no ship follower I can find, skipped",
                    l_Entry->ID, l_Entry->ShipmentContainerID, l_Entry->SpellID, l_Entry->ResultItemID, l_Entry->Unk1, l_Entry->Unk7, l_Entry->Flags);
                continue;
            }

            ShipShipment l_Ship;
            l_Ship.ShipmentID = l_Entry->ID;
            l_Ship.FollowerID = l_FollowerID;

            std::string l_ContainerName = l_Container->Name ? l_Container->Name->Get(sWorld->GetDefaultDbcLocale()) : "";
            GarrFollowerEntry const* l_Follower = sGarrFollowerStore.LookupEntry(l_FollowerID);
            CreatureTemplate const* l_Template = nullptr;

            for (uint32 l_Faction = 0; l_Faction < FactionIndex::Max && !l_Template; ++l_Faction)
                l_Template = sObjectMgr->GetCreatureTemplate(l_Follower->CreatureID[l_Faction]);

            if (l_Template && !l_Template->Name.empty())
                l_Ship.Name = l_Template->Name;
            else if (!l_ContainerName.empty())
                l_Ship.Name = l_ContainerName;
            else
                l_Ship.Name = "Ship " + std::to_string(l_FollowerID);

            m_ShipShipments.push_back(l_Ship);

            TC_LOG_INFO("server.loading", "Garrison shipyard: CharShipment %u -> ship follower %u \"%s\" (from %s, creature H %u / A %u, flags %u)",
                l_Entry->ID, l_FollowerID, l_Ship.Name.c_str(), l_Source, l_Follower->CreatureID[FactionIndex::Horde], l_Follower->CreatureID[FactionIndex::Alliance], l_Entry->Flags);
        }

        /// Ordinary shipments first: GetShipShipments keeps the first shipment of each ship, quest / internal
        /// variants of the same ship only when there is nothing else
        std::stable_sort(m_ShipShipments.begin(), m_ShipShipments.end(), [](ShipShipment const& p_A, ShipShipment const& p_B) -> bool
        {
            CharShipmentEntry const* l_A = sCharShipmentStore.LookupEntry(p_A.ShipmentID);
            CharShipmentEntry const* l_B = sCharShipmentStore.LookupEntry(p_B.ShipmentID);
            bool l_ASpecial = l_A && (l_A->Flags & (CharShipmentFlags::Quest | CharShipmentFlags::Internal));
            bool l_BSpecial = l_B && (l_B->Flags & (CharShipmentFlags::Quest | CharShipmentFlags::Internal));
            return !l_ASpecial && l_BSpecial;
        });

        TC_LOG_INFO("server.loading", ">> Garrison shipyard: %u ship shipments usable out of %u in shipyard containers", (uint32)m_ShipShipments.size(), l_ContainerCount);

        uint32 l_NavalMissions = 0;
        for (uint32 l_I = 0; l_I < sGarrMissionStore.GetNumRows(); ++l_I)
        {
            GarrMissionEntry const* l_Mission = sGarrMissionStore.LookupEntry(l_I);

            if (l_Mission && l_Mission->FollowerType == FollowerType::Ship)
                ++l_NavalMissions;
        }

        uint32 l_ShipFollowers = 0;
        for (uint32 l_I = 0; l_I < sGarrFollowerStore.GetNumRows(); ++l_I)
        {
            GarrFollowerEntry const* l_Follower = sGarrFollowerStore.LookupEntry(l_I);

            if (l_Follower && l_Follower->Type == FollowerType::Ship)
                ++l_ShipFollowers;
        }

        LoadShipyardDbSpawns();

        TC_LOG_INFO("server.loading", ">> Garrison shipyard: %u naval missions and %u ship followers in the DB2 files", l_NavalMissions, l_ShipFollowers);

        /// Shipyard levels known by the client data (a level 2 row enables the upgrade at the shipyard foreman)
        for (uint32 l_I = 0; l_I < sGarrBuildingStore.GetNumRows(); ++l_I)
        {
            GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(l_I);

            if (!l_Building || l_Building->Type != Globals::ShipyardBuildingType)
                continue;

            TC_LOG_INFO("server.loading", ">> Garrison shipyard: building %u level %u, cost %u gold + %u of currency %u, bonus %u",
                l_Building->ID, l_Building->Level, l_Building->CostMoney, l_Building->CostCurrencyAmount, l_Building->CostCurrencyID, l_Building->BonusAmount);
        }
    }

    /// Creatures the world DB spawns in the shipyard maps
    void ShipmentManager::LoadShipyardDbSpawns()
    {
        std::lock_guard<std::mutex> l_Guard(m_ShipyardDbSpawnsLock);
        m_ShipyardDbSpawns.clear();

        QueryResult l_Result = WorldDatabase.PQuery("SELECT DISTINCT `id`, `map` FROM `creature` WHERE `map` IN (%u, %u)",
            uint32(ShipyardMapId::Alliance), uint32(ShipyardMapId::Horde));

        if (l_Result)
        {
            do
            {
                Field* l_Fields = l_Result->Fetch();
                m_ShipyardDbSpawns.insert(std::make_pair(l_Fields[1].GetUInt32(), l_Fields[0].GetUInt32()));
            }
            while (l_Result->NextRow());
        }

        bool l_TableA   = m_ShipyardDbSpawns.count(std::make_pair(uint32(ShipyardMapId::Alliance), uint32(ShipyardNPCs::FleetCommandTable))) != 0;
        bool l_TableH   = m_ShipyardDbSpawns.count(std::make_pair(uint32(ShipyardMapId::Horde), uint32(ShipyardNPCs::FleetCommandTable))) != 0;
        bool l_ForemanA = m_ShipyardDbSpawns.count(std::make_pair(uint32(ShipyardMapId::Alliance), uint32(ShipyardNPCs::ForemanAlliance))) != 0;
        bool l_ForemanH = m_ShipyardDbSpawns.count(std::make_pair(uint32(ShipyardMapId::Horde), uint32(ShipyardNPCs::ForemanHorde))) != 0;

        TC_LOG_INFO("server.loading", ">> Garrison shipyard: %u creature entries spawned in the shipyard maps by the world DB - Fleet Command Table A %s / H %s, foreman A %s / H %s%s",
            (uint32)m_ShipyardDbSpawns.size(), l_TableA ? "yes" : "no", l_TableH ? "yes" : "no", l_ForemanA ? "yes" : "no", l_ForemanH ? "yes" : "no",
            (l_TableA && l_TableH && l_ForemanA && l_ForemanH) ? "" : " (missing ones are summoned at approximate positions, place them with .shipyard spawn)");
    }

    bool ShipmentManager::HasShipyardDbSpawn(uint32 p_MapID, uint32 p_Entry) const
    {
        std::lock_guard<std::mutex> l_Guard(m_ShipyardDbSpawnsLock);
        return m_ShipyardDbSpawns.count(std::make_pair(p_MapID, p_Entry)) != 0;
    }

    void ShipmentManager::AddShipyardDbSpawn(uint32 p_MapID, uint32 p_Entry)
    {
        std::lock_guard<std::mutex> l_Guard(m_ShipyardDbSpawnsLock);
        m_ShipyardDbSpawns.insert(std::make_pair(p_MapID, p_Entry));
    }

    /// Ship shipments the given faction can order
    std::vector<ShipmentManager::ShipShipment> ShipmentManager::GetShipShipments(uint32 p_FactionIndex) const
    {
        std::vector<ShipShipment> l_Result;

        for (ShipShipment const& l_Ship : m_ShipShipments)
        {
            GarrFollowerEntry const* l_Follower = sGarrFollowerStore.LookupEntry(l_Ship.FollowerID);

            if (!l_Follower || p_FactionIndex >= FactionIndex::Max)
                continue;

            /// A ship with a creature for one faction only belongs to that faction; one with none is for both
            bool l_HasAnyCreature = l_Follower->CreatureID[FactionIndex::Horde] || l_Follower->CreatureID[FactionIndex::Alliance];

            if (l_HasAnyCreature && !l_Follower->CreatureID[p_FactionIndex])
                continue;

            /// Same ship listed twice (several shipments for one follower): keep the first one
            if (std::find_if(l_Result.begin(), l_Result.end(), [&l_Ship](ShipShipment const& p_Other) { return p_Other.FollowerID == l_Ship.FollowerID; }) != l_Result.end())
                continue;

            l_Result.push_back(l_Ship);
        }

        return l_Result;
    }

    /// Ship follower created by a ship shipment
    uint32 ShipmentManager::GetShipFollowerForShipment(uint32 p_ShipmentID) const
    {
        for (ShipShipment const& l_Ship : m_ShipShipments)
        {
            if (l_Ship.ShipmentID == p_ShipmentID)
                return l_Ship.FollowerID;
        }

        return 0;
    }

}   ///< namespace Garrison
}   ///< namespace MS
#endif
