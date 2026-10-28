////////////////////////////////////////////////////////////////////////////////
//
// Project-Hellscream https://hellscream.org
// Copyright (C) 2018-2020 Project-Hellscream-6.2
// Discord https://discord.gg/CWCF3C9
//
////////////////////////////////////////////////////////////////////////////////

#ifndef CROSS
#include "GarrisonSiteBase.hpp"
#include "Group.h"
#include "GarrisonShipmentManager.hpp"

namespace MS { namespace Garrison { namespace Sites
{
    /// Constructor
    /// @p_Map : Target map
    GarrisonSiteBase::GarrisonSiteBase(Map* p_Map)
        : InstanceScript(p_Map), m_OwnerGUID(0)
    {

    }
    /// Destructor
    GarrisonSiteBase::~GarrisonSiteBase()
    {
        if (Player * l_Player = HashMapHolder<Player>::Find(m_OwnerGUID))
        {
            if (l_Player->GetGarrison())
                l_Player->GetGarrison()->_SetGarrisonScript(nullptr);
        }
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// When a creature is created
    /// @p_Creature : Created creature instance
    void GarrisonSiteBase::OnCreatureCreate(Creature * p_Creature)
    {
        if (!p_Creature)
            return;

        uint32 l_CreatureEntry = p_Creature->GetEntry();

        if (m_CreaturesPerEntry.find(l_CreatureEntry) == m_CreaturesPerEntry.end())
            m_CreaturesPerEntry[l_CreatureEntry] = std::set<uint64>();

        std::set<uint64> * l_GUIDs = &m_CreaturesPerEntry[l_CreatureEntry];

        if (std::find(l_GUIDs->begin(), l_GUIDs->end(), p_Creature->GetGUID()) == l_GUIDs->end())
            l_GUIDs->emplace(p_Creature->GetGUID());
    }
    /// When a game object is created
    /// @p_Gameobject : Created game object instance
    void GarrisonSiteBase::OnGameObjectCreate(GameObject * p_Gameobject)
    {
        if (!p_Gameobject)
            return;

        uint32 l_GameObjectEntry = p_Gameobject->GetEntry();

        if (m_GameObjectsPerEntry.find(l_GameObjectEntry) == m_GameObjectsPerEntry.end())
            m_GameObjectsPerEntry[l_GameObjectEntry] = std::set<uint64>();

        std::set<uint64> * l_GUIDs = &m_GameObjectsPerEntry[l_GameObjectEntry];

        if (std::find(l_GUIDs->begin(), l_GUIDs->end(), p_Gameobject->GetGUID()) == l_GUIDs->end())
            l_GUIDs->emplace(p_Gameobject->GetGUID());
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// Get UInt32 value by ID
    /// @p_ID : Value ID
    uint32 GarrisonSiteBase::GetData(uint32 p_ID)
    {
        return m_Data32[p_ID];
    }
    /// Set UInt32 value
    /// @p_ID    : Value ID
    /// @p_Value : Value
    void GarrisonSiteBase::SetData(uint32 p_ID, uint32 p_Value)
    {
        m_Data32[p_ID] = p_Value;
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// Called when a player successfully enters the instance.
    /// @p_Player : Entered player instance
    void GarrisonSiteBase::OnPlayerEnter(Player * p_Player)
    {
        if (!p_Player->IsInWorld())
            return;

        p_Player->GetMap()->SetObjectVisibility(400.0f);

        InstanceScript::OnPlayerEnter(p_Player);

        m_Players.emplace(p_Player->GetGUID());

        Group * l_Group = p_Player->GetGroup();
        if (!l_Group || l_Group->IsLeader(p_Player->GetGUID()))
        {
            if (p_Player->GetGarrison())
            {
                p_Player->GetGarrison()->_SetGarrisonScript(this);

                m_OwnerGUID = p_Player->GetGUID();
                OnOwnerEnter(p_Player);
                OnOwnerLevelChange(p_Player->getLevel());

                if (p_Player->GetTeamId() == TEAM_ALLIANCE)
                {
                    if (p_Player->IsQuestRewarded(Quests::Alliance_ClearingTheGarden) && !p_Player->GetGarrison()->HasBuildingType(Building::Type::Farm)
                        && p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Farm, true).DatabaseID != 0)
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Farm, true).BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            p_Player->GetGarrison()->ActivateBuilding(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Farm, true).PlotInstanceID);
                    }

                    if (p_Player->IsQuestRewarded(Quests::Alliance_ThingsAreNotGorenOurWay) && !p_Player->GetGarrison()->HasBuildingType(Building::Type::Mine)
                        && p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Mine, true).DatabaseID != 0)
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Mine, true).BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            p_Player->GetGarrison()->ActivateBuilding(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Mine, true).PlotInstanceID);
                    }

                    if (p_Player->IsQuestRewarded(Quests::Alliance_AnglinInOurGarrison) && !p_Player->GetGarrison()->HasBuildingType(Building::Type::Fishing)
                        && p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Fishing, true).DatabaseID != 0)
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Fishing, true).BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            p_Player->GetGarrison()->ActivateBuilding(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Fishing, true).PlotInstanceID);
                    }
                }
                else
                {
                    if (p_Player->IsQuestRewarded(Quests::Horde_ClearingTheGarden) && !p_Player->GetGarrison()->HasBuildingType(Building::Type::Farm)
                        && p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Farm, true).DatabaseID != 0)
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Farm, true).BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            p_Player->GetGarrison()->ActivateBuilding(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Farm, true).PlotInstanceID);
                    }

                    if (p_Player->IsQuestRewarded(Quests::Horde_ThingsAreNotGorenOurWay) && !p_Player->GetGarrison()->HasBuildingType(Building::Type::Mine)
                        && p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Mine, true).DatabaseID != 0)
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Mine, true).BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            p_Player->GetGarrison()->ActivateBuilding(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Mine, true).PlotInstanceID);
                    }

                    if (p_Player->IsQuestRewarded(Quests::Horde_AnglinInOurGarrison) && !p_Player->GetGarrison()->HasBuildingType(Building::Type::Fishing)
                        && p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Fishing, true).DatabaseID != 0)
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Fishing, true).BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            p_Player->GetGarrison()->ActivateBuilding(p_Player->GetGarrison()->GetBuildingWithType(Building::Type::Fishing, true).PlotInstanceID);
                    }
                }

                /// Draevor: the prebuilt Menagerie (level 3 garrison, plot 81) had no way to become active: as a prebuilt
                /// building it gets no Finalize object and its unlock quests cannot be completed. Activate the level 1
                /// building once the owner meets its building conditions (level 98, see gBuildingConditions); level 2/3
                /// upgrades keep the normal Finalize object.
                {
                    Manager* l_Garrison = p_Player->GetGarrison();
                    GarrisonBuilding l_Menagerie = l_Garrison->GetBuildingWithType(Building::Type::PetMenagerie, true);

                    if (l_Menagerie.DatabaseID != 0 && !l_Menagerie.Active
                        && sGarrisonBuildingManager->MatchsConditionsForBuilding(l_Menagerie.BuildingID, p_Player))
                    {
                        GarrBuildingEntry const* l_Building = sGarrBuildingStore.LookupEntry(l_Menagerie.BuildingID);

                        if (l_Building && l_Building->Level <= 1)
                            l_Garrison->ActivateBuilding(l_Menagerie.PlotInstanceID);
                    }
                }

                /// Draevor: grant the shipyard to owners that qualify (see Manager::CheckShipyardUnlock)
                p_Player->GetGarrison()->CheckShipyardUnlock();

            }
        }
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// When the owner player change level
    /// @p_Level : New owner level
    void GarrisonSiteBase::OnOwnerLevelChange(uint32 p_Level)
    {
        for (uint32 l_I = 0; l_I < (sizeof(gGarrisonLevelUpdateCreatures) / sizeof(gGarrisonLevelUpdateCreatures[0])); ++l_I)
        {
            uint32 const l_Entry = gGarrisonLevelUpdateCreatures[l_I];

            if (m_CreaturesPerEntry.find(l_Entry) == m_CreaturesPerEntry.end())
                continue;

            std::set<uint64>& l_Guids = m_CreaturesPerEntry[l_Entry];

            for (auto l_It = l_Guids.begin(); l_It != l_Guids.end(); ++l_It)
            {
                uint64 l_Guid = *l_It;

                if (Creature * l_Creature = HashMapHolder<Creature>::Find(l_Guid))
                {
                    l_Creature->SetLevel(p_Level);
                    l_Creature->UpdateStatsForLevel();
                }
            }
        }
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// Get owner player instance
    Player* GarrisonSiteBase::GetOwner()
    {
        return HashMapHolder<Player>::Find(m_OwnerGUID);
    }

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    /// Draevor: summon the shipyard NPCs the world DB does not spawn
    void GarrisonSiteBase::SummonMissingShipyardNPCs(Player* p_Owner, Position const& p_TablePos, uint32 p_ForemanEntry, Position const& p_ForemanPos)
    {
        if (!p_Owner || !p_Owner->GetGarrison() || !p_Owner->GetGarrison()->HasShipyard())
            return;

        if (!sWorld->getBoolConfig(CONFIG_GARRISON_SHIPYARD_AUTO_SPAWN_NPCS))
            return;

        std::vector<std::pair<uint32, Position>> l_Spawns;
        l_Spawns.push_back(std::make_pair(uint32(ShipyardNPCs::FleetCommandTable), p_TablePos));
        l_Spawns.push_back(std::make_pair(p_ForemanEntry, p_ForemanPos));

        for (auto const& l_Spawn : l_Spawns)
        {
            /// Placed by the world DB (or .shipyard spawn): nothing to do
            if (sGarrisonShipmentManager->HasShipyardDbSpawn(instance->GetId(), l_Spawn.first))
                continue;

            /// Already summoned in this instance
            auto l_Itr = m_CreaturesPerEntry.find(l_Spawn.first);
            if (l_Itr != m_CreaturesPerEntry.end() && !l_Itr->second.empty())
                continue;

            if (!sObjectMgr->GetCreatureTemplate(l_Spawn.first))
                continue;

            Position l_Pos = l_Spawn.second;
            float l_Ground = instance->GetHeight(PHASEMASK_NORMAL, l_Pos.m_positionX, l_Pos.m_positionY, l_Pos.m_positionZ + 5.0f);

            if (l_Ground > INVALID_HEIGHT && std::fabs(l_Ground - l_Pos.m_positionZ) < 10.0f)
                l_Pos.m_positionZ = l_Ground;

            if (!instance->SummonCreature(l_Spawn.first, l_Pos))
                TC_LOG_ERROR("server.worldserver", "Garrison shipyard: creature %u could not be summoned in map %u", l_Spawn.first, instance->GetId());
        }
    }

}   ///< namespace Sites
}   ///< namespace Garrison
}   ///< namespace MS
#endif
