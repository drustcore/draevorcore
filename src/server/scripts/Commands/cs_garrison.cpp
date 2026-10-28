#ifndef CROSS
#include "ScriptMgr.h"
#include "GameEventMgr.h"
#include "Chat.h"
#include "GarrisonMgr.hpp"
#include "ObjectMgr.h"
#include "ObjectAccessor.h"
#include "Creature.h"
#include "Map.h"
#include "TemporarySummon.h"
#include "GarrisonShipmentManager.hpp"
#include "../Draenor/Garrison/GarrisonScriptData.hpp"
#include <sstream>

/// Garrison commands
class garrison_commandscript: public CommandScript
{
    public:
        /// Constructor
        garrison_commandscript()
            : CommandScript("garrison_commandscript")
        {

        }

        /// Get command table
        ChatCommand* GetCommands() const
        {
            static ChatCommand blueprintCommandTable[] =
            {
                { "learn", SEC_ADMINISTRATOR, true,  &HandleBlueprintLearnCommand, "", NULL },
                { NULL,        0,             false, NULL,                         "", NULL }
            };

            static ChatCommand plotCommandTable[] =
            {
                { "info",    SEC_ADMINISTRATOR, true,  &HandlePlotInfoCommand,   "", NULL },
                { "add",     SEC_ADMINISTRATOR, true,  &HandlePlotAddCommand,    "", NULL },
                { "del",     SEC_ADMINISTRATOR, true,  &HandlePlotDelCommand,    "", NULL },
                { "import",  SEC_ADMINISTRATOR, true,  &HandlePlotImportCommand, "", NULL },
                { NULL,        0,               false, NULL,                     "", NULL }
            };

            static ChatCommand followerCommandTable[] =
            {
                { "add",        SEC_ADMINISTRATOR, true,  &HandleFollowerAddCommand,     "", NULL },
                { "addlist",    SEC_ADMINISTRATOR, true,  &HandleFolloweraddlistCommand, "", NULL },
                { "remove",     SEC_ADMINISTRATOR, true,  &HandleFollowerRemoveCommand,  "", NULL },
                { "reroll",     SEC_ADMINISTRATOR, true,  &HandleFollowerRerollCommand,  "", NULL },
                { "list",       SEC_ADMINISTRATOR, true,  &HandleFollowerListCommand,    "", NULL },
                { "promote",    SEC_ADMINISTRATOR, true,  &HandleFollowerPromoteCommand, "", NULL },
                { NULL,        0,                  false, NULL,                          "", NULL }
            };

            static ChatCommand missionCommandTable[] =
            {
                { "add",            SEC_ADMINISTRATOR, true,  &HandleMissionAddCommand,         "", NULL },
                { "completeall",    SEC_ADMINISTRATOR, true,  &HandleMissionCompleteAllCommand, "", NULL },
                { "reroll",         SEC_ADMINISTRATOR, true,  &HandleMissionRerollCommand,      "", NULL },
                { NULL,        0,                      false, NULL,                             "", NULL }
            };

            static ChatCommand buildingCommandTable[] =
            {
                { "complete",         SEC_ADMINISTRATOR, true,  &HandleBuildingCompleteCommand,         "", NULL },
                { NULL,               0,                 false, NULL,                                   "", NULL }
            };

            static ChatCommand shipmentCommandTable[] =
            {
                { "complete",         SEC_ADMINISTRATOR, true,  &HandleShipmentCompleteCommand,         "", NULL },
                { NULL,               0,                 false, NULL,                                   "", NULL }
            };

            static ChatCommand garrisonCommandTable[] =
            {
                { "blueprint",       SEC_ADMINISTRATOR,  true,   NULL,                             "", blueprintCommandTable },
                { "plot",            SEC_ADMINISTRATOR,  true,   NULL,                             "", plotCommandTable      },
                { "follower",        SEC_ADMINISTRATOR,  true,   NULL,                             "", followerCommandTable  },
                { "mission" ,        SEC_ADMINISTRATOR,  true,   NULL,                             "", missionCommandTable   },
                { "building",        SEC_ADMINISTRATOR,  true,   NULL,                             "", buildingCommandTable  },
                { "shipment",        SEC_ADMINISTRATOR,  true,   NULL,                             "", shipmentCommandTable  },
                { "info",            SEC_ADMINISTRATOR,  true,   &HandleGarrisonInfo,              "", NULL                  },
                { "setlevel",        SEC_ADMINISTRATOR,  true,   &HandleGarrisonSetLevel,          "", NULL                  },
                { "create",          SEC_ADMINISTRATOR,  true,   &HandleGarrisonCreate,            "", NULL                  },
                { "prepare",         SEC_ADMINISTRATOR,  true,   &HandleGarrisonPrepare,           "", NULL                  },
                { "delete",          SEC_CONSOLE,        true,   &HandleGarrisonDelete,            "", NULL                  },
                { "resetdailydata",  SEC_ADMINISTRATOR,  true,   &HandleGarrisonResetDailyDatas,   "", NULL                  },
                { "resetweeklydata", SEC_ADMINISTRATOR,  true,   &HandleGarrisonResetWeeklyDatas,  "", NULL                  },
                { NULL,              0,                  false,  NULL,                             "", NULL                  }
            };

            /// Draevor: shipyard commands, on the selected player (or yourself)
            static ChatCommand shipyardCommandTable[] =
            {
                { "info",       SEC_ADMINISTRATOR, false, &HandleShipyardInfo,     "", NULL },
                { "create",     SEC_ADMINISTRATOR, false, &HandleShipyardCreate,   "", NULL },
                { "finish",     SEC_ADMINISTRATOR, false, &HandleShipyardFinish,   "", NULL },
                { "missions",   SEC_ADMINISTRATOR, false, &HandleShipyardMissions, "", NULL },
                { "open",       SEC_ADMINISTRATOR, false, &HandleShipyardInfo,     "", NULL },
                { "upgrade",    SEC_ADMINISTRATOR, false, &HandleShipyardUpgrade,  "", NULL },
                { "spawn",      SEC_ADMINISTRATOR, false, &HandleShipyardSpawn,    "", NULL },
                { NULL,         0,                 false, NULL,                    "", NULL }
            };

            static ChatCommand commandTable[] =
            {
                { "garrison",   SEC_ADMINISTRATOR, false, NULL, "", garrisonCommandTable },
                { "shipyard",   SEC_ADMINISTRATOR, false, NULL, "", shipyardCommandTable },
                { NULL,         0,                 false, NULL, "", NULL                 }
            };
            return commandTable;
        }

        static bool HandleGarrisonInfo(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            const GarrSiteLevelEntry* l_Entry = l_TargetPlayer->GetGarrison()->GetGarrisonSiteLevelEntry();

            if (!l_Entry)
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            p_Handler->PSendSysMessage("Garrison info");
            p_Handler->PSendSysMessage("Level : %u SiteLevelID : %u MapID : %u FactionID : %u", l_Entry->Level, l_Entry->SiteID, l_Entry->MapID, (uint32)l_TargetPlayer->GetGarrison()->GetGarrisonFactionIndex());
            p_Handler->PSendSysMessage("Cache Resource : %u", l_TargetPlayer->GetGarrison()->GetGarrisonCacheTokenCount());

            return true;
        }

        static bool HandleGarrisonSetLevel(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (p_Args != 0)
            {
                uint32 l_Level = atoi(p_Args);

                if (!l_Level)
                    return false;

                l_TargetPlayer->GetGarrison()->SetLevel(l_Level);
            }

            return true;
        }

        /// This is a debug command, only devs should use it
        static bool HandleGarrisonPrepare(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_Target = p_Handler->getSelectedPlayer();
            if (!l_Target)
            {
                p_Handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            /// check online security
            if (p_Handler->HasLowerSecurity(l_Target, 0))
                return false;

            std::string targetNameLink = p_Handler->GetNameLink(l_Target);

            if (l_Target->isInFlight())
            {
                p_Handler->PSendSysMessage(LANG_CHAR_IN_FLIGHT, targetNameLink.c_str());
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            /// Set higher speed
            l_Target->SetSpeed(MOVE_WALK, 5.0f, true);
            l_Target->SetSpeed(MOVE_RUN, 5.0f, true);
            l_Target->SetSpeed(MOVE_SWIM, 5.0f, true);
            l_Target->SetSpeed(MOVE_FLIGHT, 5.0f, true);

            /// Set fly
            l_Target->SetCanFly(true);

            /// Set Garrison resources + money at high values
            l_Target->ModifyCurrency(CurrencyTypes::CURRENCY_TYPE_GARRISON_RESSOURCES, 10000, true, true);
            l_Target->ModifyMoney(1000000000);

            /// Set max level to be able to test everything
            if (l_Target->getLevel() < 90)
                l_Target->SetLevel(100);

            /// Create Garrison if player doesn't have it
            HandleGarrisonCreate(p_Handler, "");

            return true;
        }

        static bool HandleGarrisonCreate(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer)
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (l_TargetPlayer->GetGarrison())
            {
                p_Handler->PSendSysMessage("Player already have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            l_TargetPlayer->CreateGarrison();

            uint32 l_MovieID = l_TargetPlayer->GetGarrison()->GetGarrisonSiteLevelEntry()->MovieID;
            uint32 l_MapID   = l_TargetPlayer->GetGarrison()->GetGarrisonSiteLevelEntry()->MapID;
            uint32 l_TeamID  = l_TargetPlayer->GetTeamId();

            l_TargetPlayer->AddMovieDelayedTeleport(l_MovieID, l_MapID, MS::Garrison::gGarrisonCreationCoords[l_TeamID][0],
                                                                        MS::Garrison::gGarrisonCreationCoords[l_TeamID][1],
                                                                        MS::Garrison::gGarrisonCreationCoords[l_TeamID][2],
                                                                        MS::Garrison::gGarrisonCreationCoords[l_TeamID][3]);

            l_TargetPlayer->SendMovieStart(l_MovieID);

            if (l_TeamID == TEAM_ALLIANCE)
            {
                l_TargetPlayer->AddQuest(sObjectMgr->GetQuestTemplate(MS::Garrison::Quests::QUEST_ETABLISH_YOUR_GARRISON_A), l_TargetPlayer);
                l_TargetPlayer->CompleteQuest(MS::Garrison::Quests::QUEST_ETABLISH_YOUR_GARRISON_A, false);
            }
            else if (l_TeamID == TEAM_HORDE)
            {
                l_TargetPlayer->AddQuest(sObjectMgr->GetQuestTemplate(MS::Garrison::Quests::QUEST_ETABLISH_YOUR_GARRISON_H), l_TargetPlayer);
                l_TargetPlayer->CompleteQuest(MS::Garrison::Quests::QUEST_ETABLISH_YOUR_GARRISON_H, false);
            }

            /// HACK until shadowmoon quest are done : add follower Qiana Moonshadow / Olin Umberhide
            l_TargetPlayer->GetGarrison()->AddFollower(34);
            l_TargetPlayer->GetGarrison()->AddFollower(89);
            l_TargetPlayer->GetGarrison()->AddFollower(92);

            return true;
        }

        static bool HandleGarrisonDelete(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer)
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!l_TargetPlayer->GetGarrison())
            {
                p_Handler->PSendSysMessage("Player doesnt have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            l_TargetPlayer->DeleteGarrison();

            if (l_TargetPlayer->GetCurrency(MS::Garrison::Globals::CurrencyID, false))
                l_TargetPlayer->ModifyCurrency(MS::Garrison::Globals::CurrencyID, -(int32)l_TargetPlayer->GetCurrency(MS::Garrison::Globals::CurrencyID, false));

            return true;
        }

        static bool HandleGarrisonResetDailyDatas(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer)
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!l_TargetPlayer->GetGarrison())
            {
                p_Handler->PSendSysMessage("Player doesnt have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            l_TargetPlayer->ResetDailyGarrisonDatas();

            return true;
        }

        static bool HandleGarrisonResetWeeklyDatas(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer)
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!l_TargetPlayer->GetGarrison())
            {
                p_Handler->PSendSysMessage("Player doesnt have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            l_TargetPlayer->ResetWeeklyGarrisonDatas();

            return true;
        }

        static bool HandleBlueprintLearnCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (p_Args != 0)
            {
                std::string l_Args = p_Args;

                if (l_Args == "all")
                {
                    for (uint32 l_I = 0; l_I < sGarrBuildingStore.GetNumRows(); ++l_I)
                    {
                        const GarrBuildingEntry* l_Entry = sGarrBuildingStore.LookupEntry(l_I);

                        if (l_Entry)
                            l_TargetPlayer->GetGarrison()->LearnBlueprint(l_Entry->ID);
                    }

                    return true;
                }
                else
                {
                    uint32 l_Blueprint = atoi(p_Args);

                    if (!l_Blueprint)
                        return false;

                    return l_TargetPlayer->GetGarrison()->LearnBlueprint(l_Blueprint);
                }
            }

            return true;
        }

        static bool HandlePlotInfoCommand(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->GetSession()->GetPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage("You don't have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            MS::Garrison::GarrisonPlotInstanceInfoLocation l_Info = l_TargetPlayer->GetGarrison()->GetPlot(l_TargetPlayer->GetPositionX(), l_TargetPlayer->GetPositionY(), l_TargetPlayer->GetPositionZ());
            if (!l_Info.PlotInstanceID)
            {
                p_Handler->SendSysMessage("Plot not found");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            p_Handler->PSendSysMessage("Plot instance id %u type %u", l_Info.PlotInstanceID, l_TargetPlayer->GetGarrison()->GetPlotType(l_Info.PlotInstanceID));
            p_Handler->PSendSysMessage("Position %f %f %f %f", l_Info.X, l_Info.Y, l_Info.Z, l_Info.O);

            MS::Garrison::GarrisonBuilding l_Building = l_TargetPlayer->GetGarrison()->GetBuilding(l_Info.PlotInstanceID);

            if (l_Building.BuildingID)
            {
                const GarrBuildingEntry* l_Entry = sGarrBuildingStore.LookupEntry(l_Building.BuildingID);

                p_Handler->PSendSysMessage("Building : %u - %s", l_Entry->ID, l_TargetPlayer->GetGarrison()->GetGarrisonFactionIndex() == MS::Garrison::FactionIndex::Alliance ? l_Entry->NameAlliance : l_Entry->NameHorde);
                p_Handler->PSendSysMessage("Active %u Level %u", l_Building.Active, l_Entry->Level);
            }

            float l_X = l_TargetPlayer->GetPositionX();
            float l_Y = l_TargetPlayer->GetPositionY();
            float l_Z = l_TargetPlayer->GetPositionZ();
            float l_O = l_TargetPlayer->GetOrientation();

            G3D::Matrix3 l_Mat = G3D::Matrix3::identity();
            l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), -l_Info.O);

            G3D::Vector3 l_ElementPosition = G3D::Vector3(l_X, l_Y, 0);
            l_ElementPosition  -= G3D::Vector3(l_Info.X, l_Info.Y, 0);
            l_ElementPosition   = l_Mat *l_ElementPosition;
            l_ElementPosition.z = l_Z - l_Info.Z;

            float l_Orientation = Position::NormalizeOrientation((2 * M_PI) - Position::NormalizeOrientation(l_Info.O - l_O));

            p_Handler->PSendSysMessage("Relative location X:%f Y:%f Z:%f O:%f", l_ElementPosition.x, l_ElementPosition.y, l_ElementPosition.z, l_Orientation);

#ifdef WIN32
            char   l_Buffer[120];
            char* lPtrData = nullptr;

            sprintf(l_Buffer, "{ %.4ff, %.4ff, %.4ff, %.4ff },", l_ElementPosition.x, l_ElementPosition.y, l_ElementPosition.z, l_Orientation);

            HANDLE l_Handle;

            int l_BufferSize = strlen(l_Buffer);

            l_Handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, l_BufferSize + 1);

            lPtrData = (char*)GlobalLock(l_Handle);
            memcpy(lPtrData, l_Buffer, l_BufferSize + 1);

            GlobalUnlock(l_Handle);

            OpenClipboard(nullptr);
            EmptyClipboard();
            SetClipboardData(CF_TEXT, l_Handle);
            CloseClipboard();
#endif

            return true;
        }

        static bool HandlePlotAddCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_Player = p_Handler->GetSession()->GetPlayer();

            if (!l_Player || !l_Player->GetGarrison())
            {
                p_Handler->SendSysMessage("You don't have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            MS::Garrison::GarrisonPlotInstanceInfoLocation l_Info = l_Player->GetGarrison()->GetPlot(l_Player->GetPositionX(), l_Player->GetPositionY(), l_Player->GetPositionZ());

            if (!l_Info.PlotInstanceID)
            {
                p_Handler->SendSysMessage("Plot not found");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            MS::Garrison::GarrisonBuilding l_Building = l_Player->GetGarrison()->GetBuilding(l_Info.PlotInstanceID);

            if (!l_Building.BuildingID)
            {
                p_Handler->SendSysMessage("Building not found");
                p_Handler->SetSentErrorMessage(true);
            }

            int32 l_ElemEntry = atoi(p_Args);
            float l_X = l_Player->GetPositionX();
            float l_Y = l_Player->GetPositionY();
            float l_Z = l_Player->GetPositionZ();
            float l_O = l_Player->GetOrientation();

            G3D::Matrix3 l_Mat = G3D::Matrix3::identity();
            l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), -l_Info.O);

            G3D::Vector3 l_ElementPosition = G3D::Vector3(l_X, l_Y, 0);
            l_ElementPosition -= G3D::Vector3(l_Info.X, l_Info.Y, 0);
            l_ElementPosition = l_Mat *l_ElementPosition;
            l_ElementPosition.z = l_Z - l_Info.Z;

            if (l_ElemEntry > 0)
                l_ElementPosition.z += 0.5f;

            int32 l_TableIndex = l_Player->GetGarrison()->GetPlotType(l_Info.PlotInstanceID);
            if (l_Building.Active)
                l_TableIndex = -int32(l_Building.BuildingID);

            GarrisonPlotBuildingContent l_NewData;
            l_NewData.PlotTypeOrBuilding    = l_TableIndex;
            l_NewData.CreatureOrGob         = l_ElemEntry;
            l_NewData.FactionIndex          = l_Player->GetGarrison()->GetGarrisonFactionIndex();
            l_NewData.X                     = l_ElementPosition.x;
            l_NewData.Y                     = l_ElementPosition.y;
            l_NewData.Z                     = l_ElementPosition.z;
            l_NewData.O                     = Position::NormalizeOrientation((2 * M_PI) - Position::NormalizeOrientation(l_Info.O - l_O));

            sObjectMgr->AddGarrisonPlotBuildingContent(l_NewData);

            /// Test code
            if (true)
            {
                G3D::Vector3 l_NonRotatedPosition;

                l_Mat = G3D::Matrix3::identity();
                l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), -l_Info.O);

                /// transform plot coord
                l_NonRotatedPosition = l_Mat * G3D::Vector3(l_Info.X, l_Info.Y, l_Info.Z);

                G3D::Vector3 l_Position = G3D::Vector3(l_ElementPosition.x, l_ElementPosition.y, 0);

                l_Mat = G3D::Matrix3::identity();
                l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), l_Info.O);

                l_Position.x += l_NonRotatedPosition.x;
                l_Position.y += l_NonRotatedPosition.y;

                l_Position = l_Mat * l_Position;

                l_Position.z = l_ElementPosition.z + l_Info.Z;

                p_Handler->PSendSysMessage("Spawn coord %f %f %f %f", l_X, l_Y, l_Z, l_O);
                p_Handler->PSendSysMessage("Trans coord %f %f %f %f", l_Position.x, l_Position.y, l_Position.z, l_NewData.O + l_Info.O);
            }

            l_Player->GetGarrison()->OnPlayerEnter();

            return true;
        }

        static bool HandlePlotDelCommand(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_Player     = p_Handler->GetSession()->GetPlayer();
            WorldObject* l_Target = nullptr;
            
            if (p_Handler->getSelectedCreature())
                l_Target = p_Handler->getSelectedCreature();

            if (!l_Player || !l_Player->GetGarrison())
            {
                p_Handler->SendSysMessage("You don't have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!l_Target)
            {
                p_Handler->SendSysMessage("No valid target");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            MS::Garrison::GarrisonPlotInstanceInfoLocation l_Info = l_Player->GetGarrison()->GetPlot(l_Player->GetPositionX(), l_Player->GetPositionY(), l_Player->GetPositionZ());

            if (!l_Info.PlotInstanceID)
            {
                p_Handler->SendSysMessage("Plot not found");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            G3D::Vector3 l_NonRotatedPosition;

            G3D::Matrix3 l_Mat = G3D::Matrix3::identity();
            l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), -l_Info.O);

            /// transform plot coord
            l_NonRotatedPosition = l_Mat * G3D::Vector3(l_Info.X, l_Info.Y, l_Info.Z);

            std::vector<GarrisonPlotBuildingContent> l_Contents = sObjectMgr->GetGarrisonPlotBuildingContent(l_Player->GetGarrison()->GetPlotType(l_Info.PlotInstanceID), l_Player->GetGarrison()->GetGarrisonFactionIndex());
           
            for (uint32 l_I = 0; l_I < l_Contents.size(); ++l_I)
            {
                if (l_Target->ToCreature() && l_Contents[l_I].CreatureOrGob > 0 && l_Contents[l_I].CreatureOrGob == l_Target->GetEntry())
                {
                    G3D::Vector3 l_Position = G3D::Vector3(l_Contents[l_I].X, l_Contents[l_I].Y, 0);

                    l_Mat = G3D::Matrix3::identity();
                    l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), l_Info.O);

                    l_Position.x += l_NonRotatedPosition.x;
                    l_Position.y += l_NonRotatedPosition.y;

                    l_Position = l_Mat * l_Position;

                    l_Position.z = l_Contents[l_I].Z + l_Info.Z;


                    if (l_Target->GetDistance(l_Position.x, l_Position.y, l_Position.z) < 0.2f)
                    {
                        sObjectMgr->DeleteGarrisonPlotBuildingContent(l_Contents[l_I]);
                        l_Player->GetGarrison()->OnPlayerEnter();
                        return true;
                    }
                }
                else
                {
                    /// @TODO game object case
                }
            }

            return true;
        }
        
        static bool HandlePlotImportCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_Player = p_Handler->GetSession()->GetPlayer();

            if (!l_Player || !l_Player->GetGarrison())
            {
                p_Handler->SendSysMessage("You don't have a garrison");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            MS::Garrison::GarrisonPlotInstanceInfoLocation l_Info = l_Player->GetGarrison()->GetPlot(l_Player->GetPositionX(), l_Player->GetPositionY(), l_Player->GetPositionZ());

            if (!l_Info.PlotInstanceID)
            {
                p_Handler->SendSysMessage("Plot not found");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            MS::Garrison::GarrisonBuilding l_Building = l_Player->GetGarrison()->GetBuilding(l_Info.PlotInstanceID);

            if (!l_Building.BuildingID)
            {
                p_Handler->SendSysMessage("Building not found");
                p_Handler->SetSentErrorMessage(true);
            }

            int32 l_ElemEntry = 0;
            float l_X = 0;
            float l_Y = 0;
            float l_Z = 0;
            float l_O = 0;

            Creature* l_Target = p_Handler->getSelectedCreature();

            if (l_Target)
            {
                l_ElemEntry = l_Target->GetEntry();
                l_X = l_Target->GetPositionX();
                l_Y = l_Target->GetPositionY();
                l_Z = l_Target->GetPositionZ();
                l_O = l_Target->GetOrientation();
            }
            else if (p_Args != 0)
            {
                uint32 l_GuidLow = atoi(p_Args);

                if (!l_GuidLow)
                {
                    p_Handler->PSendSysMessage(LANG_COMMAND_OBJNOTFOUND, l_GuidLow);
                    p_Handler->SetSentErrorMessage(true);
                    return false;
                }

                GameObject* l_GameObject = nullptr;

                if (GameObjectData const* l_GameObjectData = sObjectMgr->GetGOData(l_GuidLow))
                    l_GameObject = p_Handler->GetObjectGlobalyWithGuidOrNearWithDbGuid(l_GuidLow, l_GameObjectData->id);

                if (!l_GameObject)
                {
                    p_Handler->PSendSysMessage(LANG_COMMAND_OBJNOTFOUND, l_GuidLow);
                    p_Handler->SetSentErrorMessage(true);
                    return false;
                }

                l_ElemEntry = -(int32)l_GameObject->GetEntry();
                l_X = l_GameObject->GetPositionX();
                l_Y = l_GameObject->GetPositionY();
                l_Z = l_GameObject->GetPositionZ();
                l_O = l_GameObject->GetOrientation();
            }
            else
            {
                p_Handler->SendSysMessage("Not creature/gameobject selected");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            G3D::Matrix3 l_Mat = G3D::Matrix3::identity();
            l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), -l_Info.O);

            G3D::Vector3 l_ElementPosition = G3D::Vector3(l_X, l_Y, 0);
            l_ElementPosition -= G3D::Vector3(l_Info.X, l_Info.Y, 0);
            l_ElementPosition = l_Mat *l_ElementPosition;
            l_ElementPosition.z = l_Z - l_Info.Z;

            if (l_ElemEntry > 0)
                l_ElementPosition.z += 0.5f;

            int32 l_TableIndex = l_Player->GetGarrison()->GetPlotType(l_Info.PlotInstanceID);
            if (l_Building.Active)
                l_TableIndex = -int32(l_Building.BuildingID);

            GarrisonPlotBuildingContent l_NewData;
            l_NewData.PlotTypeOrBuilding    = l_TableIndex;
            l_NewData.CreatureOrGob         = l_ElemEntry;
            l_NewData.FactionIndex          = l_Player->GetGarrison()->GetGarrisonFactionIndex();
            l_NewData.X                     = l_ElementPosition.x;
            l_NewData.Y                     = l_ElementPosition.y;
            l_NewData.Z                     = l_ElementPosition.z;
            l_NewData.O                     = Position::NormalizeOrientation((2 * M_PI) - Position::NormalizeOrientation(l_Info.O - l_O));

            sObjectMgr->AddGarrisonPlotBuildingContent(l_NewData);

            /// Test code
            if (true)
            {
                G3D::Vector3 l_NonRotatedPosition;

                l_Mat = G3D::Matrix3::identity();
                l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), -l_Info.O);

                /// transform plot coord
                l_NonRotatedPosition = l_Mat * G3D::Vector3(l_Info.X, l_Info.Y, l_Info.Z);

                G3D::Vector3 l_Position = G3D::Vector3(l_ElementPosition.x, l_ElementPosition.y, 0);

                l_Mat = G3D::Matrix3::identity();
                l_Mat = l_Mat.fromAxisAngle(G3D::Vector3(0, 0, 1), l_Info.O);

                l_Position.x += l_NonRotatedPosition.x;
                l_Position.y += l_NonRotatedPosition.y;

                l_Position = l_Mat * l_Position;

                l_Position.z = l_ElementPosition.z + l_Info.Z;

                p_Handler->PSendSysMessage("Spawn coord %f %f %f %f", l_X, l_Y, l_Z, l_O);
                p_Handler->PSendSysMessage("Trans coord %f %f %f %f", l_Position.x, l_Position.y, l_Position.z, l_NewData.O + l_Info.O);
            }

            l_Player->GetGarrison()->OnPlayerEnter();

            return true;
        }

        static bool HandleFollowerPromoteCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!p_Args)
                return false;

            uint32 l_FollowerID = atoi(p_Args);
            return l_TargetPlayer->GetGarrison()->LevelUpFollower(l_FollowerID);
        }

        static bool HandleFollowerAddCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (p_Args != 0)
            {
                std::string l_Args = p_Args;

                if (l_Args == "all")
                {
                    for (uint32 l_I = 0; l_I < sGarrFollowerStore.GetNumRows(); ++l_I)
                    {
                        const GarrFollowerEntry* l_Entry = sGarrFollowerStore.LookupEntry(l_I);

                        if (l_Entry)
                            l_TargetPlayer->GetGarrison()->AddFollower(l_Entry->ID);
                    }

                    return true;
                }
                else
                {
                    uint32 l_FollowerID = atoi(p_Args);

                    if (!l_FollowerID)
                        return false;

                    return l_TargetPlayer->GetGarrison()->AddFollower(l_FollowerID);
                }
            }

            return true;
        }

        static bool HandleFolloweraddlistCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            std::vector<uint32> l_FollowerIDs = 
            {
                34,
                87,
                89,
                90,
                92,
                97,
                98,
                101,
                103,
                104,
                106,
                107,
                108,
                110,
                112,
                116,
                119,
                120,
                153,
                159,
                179,
                180,
                181,
                182,
                183,
                184,
                185,
                186,
                204,
                207,
                208,
                216,
                463,
                467,
                580,
                581,
                582
            };

            for (uint32 l_ID : l_FollowerIDs)
            {
                const GarrFollowerEntry* l_Entry = sGarrFollowerStore.LookupEntry(l_ID);

                if (l_Entry)
                    l_TargetPlayer->GetGarrison()->AddFollower(l_Entry->ID);
            }

            return true;
        }

        static bool HandleFollowerRemoveCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!p_Args)
                return false;

            uint32 l_FollowerID = atoi(p_Args);
            return l_TargetPlayer->GetGarrison()->RemoveFollower(l_FollowerID, true);
        }

        static bool HandleFollowerRerollCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (!p_Args)
                return false;

            uint32 l_FollowerID = atoi(p_Args);
            l_TargetPlayer->GetGarrison()->GenerateFollowerAbilities(l_FollowerID, true, true, true, true);

            return true;
        }

        static bool HandleFollowerListCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            uint32 l_Type  = 0;

            if (p_Args)
                l_Type = atoi(p_Args);

            auto l_List = l_TargetPlayer->GetGarrison()->GenerateFollowerTextList(l_Type);

            for (auto l_Str  : l_List)
                p_Handler->SendSysMessage(l_Str.c_str());

            return true;
        }

        static bool HandleMissionAddCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (p_Args != 0)
            {
                std::string l_Args = p_Args;

                if (l_Args == "all")
                {
                    for (uint32 l_I = 0; l_I < sGarrMissionStore.GetNumRows(); ++l_I)
                    {
                        const GarrMissionEntry* l_Entry = sGarrMissionStore.LookupEntry(l_I);

                        if (l_Entry)
                            l_TargetPlayer->GetGarrison()->AddMission(l_Entry->MissionRecID);
                    }

                    return true;
                }
                else
                {
                    uint32 l_MissionID = atoi(p_Args);

                    if (!l_MissionID)
                        return false;

                    return l_TargetPlayer->GetGarrison()->AddMission(l_MissionID);
                }
            }

            return true;
        }

        static bool HandleMissionCompleteAllCommand(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            l_TargetPlayer->GetGarrison()->SetAllInProgressMissionAsComplete();

            return true;
        }

        static bool HandleMissionRerollCommand(ChatHandler* p_Handler, char const* p_Args)
        {
            uint32 l_MissionCount = std::min(p_Args ? atoi(p_Args) : 0, 30);
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            l_TargetPlayer->GetGarrison()->UpdateMissionDistribution(true, l_MissionCount);
            return true;
         }

        static bool HandleBuildingCompleteCommand(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (MS::Garrison::Manager* l_Garr = l_TargetPlayer->GetGarrison())
            {
                MS::Garrison::GarrisonPlotInstanceInfoLocation l_Plot = l_Garr->GetPlot(l_TargetPlayer->m_positionX, l_TargetPlayer->m_positionY, l_TargetPlayer->m_positionZ);

                if (l_Plot.PlotInstanceID)
                {
                    if (!l_Garr->PlotIsFree(l_Plot.PlotInstanceID) && !l_Garr->GetBuilding(l_Plot.PlotInstanceID).Active)
                        l_Garr->ActivateBuilding(l_Plot.PlotInstanceID);
                }
            }

            return true;
        }

        static bool HandleShipmentCompleteCommand(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            if (MS::Garrison::Manager* l_Garr = l_TargetPlayer->GetGarrison())
            {
                MS::Garrison::GarrisonPlotInstanceInfoLocation l_Plot = l_Garr->GetPlot(l_TargetPlayer->m_positionX, l_TargetPlayer->m_positionY, l_TargetPlayer->m_positionZ);

                if (l_Plot.PlotInstanceID)
                {
                    std::vector<MS::Garrison::GarrisonWorkOrder>& l_PlotWorkOrder = l_Garr->GetWorkOrders();

                    if (l_PlotWorkOrder.size() > 0)
                    {
                        uint32 l_CurrentTimeStamp = time(0);

                        for (uint32 l_OrderI = 0; l_OrderI < l_PlotWorkOrder.size(); ++l_OrderI)
                            l_PlotWorkOrder[l_OrderI].CompleteTime = l_CurrentTimeStamp;
                    }
                }
            }
            return true;
        }

        /// Draevor: selected player, or the GM himself, with a garrison
        static Player* GetShipyardCommandTarget(ChatHandler* p_Handler)
        {
            Player* l_TargetPlayer = p_Handler->getSelectedPlayer();

            if (!l_TargetPlayer && p_Handler->GetSession())
                l_TargetPlayer = p_Handler->GetSession()->GetPlayer();

            if (!l_TargetPlayer || !l_TargetPlayer->GetGarrison())
            {
                p_Handler->SendSysMessage(LANG_PLAYER_NOT_FOUND);
                p_Handler->SetSentErrorMessage(true);
                return nullptr;
            }

            return l_TargetPlayer;
        }

        /// .shipyard info - shipyard state, ships and what ships the faction can order
        static bool HandleShipyardInfo(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = GetShipyardCommandTarget(p_Handler);

            if (!l_TargetPlayer)
                return false;

            MS::Garrison::Manager* l_Garrison = l_TargetPlayer->GetGarrison();

            uint32 l_NavalMissions = 0;
            for (MS::Garrison::GarrisonMission const& l_Mission : l_Garrison->GetMissions())
            {
                GarrMissionEntry const* l_Entry = sGarrMissionStore.LookupEntry(l_Mission.MissionID);

                if (l_Entry && l_Entry->FollowerType == MS::Garrison::FollowerType::Ship)
                    ++l_NavalMissions;
            }

            p_Handler->PSendSysMessage("Shipyard: %s (level %u, map %d), ships %u, being built %u, free docks %u, naval missions %u, oil %u",
                l_Garrison->HasShipyard() ? "yes" : "no", l_Garrison->GetShipyardLevel(), (int32)l_Garrison->GetShipyardMapId(),
                l_Garrison->GetShipCount(), l_Garrison->GetShipsUnderConstructionCount(), l_Garrison->GetShipyardFreeShipSlots(),
                l_NavalMissions, l_TargetPlayer->GetCurrency(MS::Garrison::ShipyardConstants::OilCurrencyID, false));

            for (MS::Garrison::ShipmentManager::ShipShipment const& l_Ship : sGarrisonShipmentManager->GetShipShipments(l_Garrison->GetGarrisonFactionIndex()))
                p_Handler->PSendSysMessage("  ship order: shipment %u -> ship follower %u (%s)", l_Ship.ShipmentID, l_Ship.FollowerID, l_Ship.Name.c_str());

            return true;
        }

        /// .shipyard create - give the shipyard (level 3 garrison needed), with the starter ships and oil
        static bool HandleShipyardCreate(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = GetShipyardCommandTarget(p_Handler);

            if (!l_TargetPlayer)
                return false;

            if (!l_TargetPlayer->GetGarrison()->CreateShipyardBySpell())
            {
                p_Handler->SendSysMessage("Shipyard not created: it already exists or the garrison is not level 3.");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            p_Handler->SendSysMessage("Shipyard created.");
            return true;
        }

        /// .shipyard finish - finish every ship under construction now
        static bool HandleShipyardFinish(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = GetShipyardCommandTarget(p_Handler);

            if (!l_TargetPlayer)
                return false;

            uint32 l_Count = 0;

            for (MS::Garrison::GarrisonWorkOrder& l_Order : l_TargetPlayer->GetGarrison()->GetWorkOrders())
            {
                if (l_Order.PlotInstanceID != MS::Garrison::Globals::ShipyardPlotID)
                    continue;

                l_Order.CompleteTime = time(nullptr);
                ++l_Count;
            }

            p_Handler->PSendSysMessage("%u ship order(s) will be delivered within a few seconds.", l_Count);
            return true;
        }

        /// .shipyard missions - refill the naval missions now
        static bool HandleShipyardMissions(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = GetShipyardCommandTarget(p_Handler);

            if (!l_TargetPlayer)
                return false;

            l_TargetPlayer->GetGarrison()->UpdateShipMissionDistribution(true);
            return HandleShipyardInfo(p_Handler, "");
        }

        /// .shipyard upgrade - next shipyard level for free (only if the client data has one, see the startup log)
        static bool HandleShipyardUpgrade(ChatHandler* p_Handler, char const* /*p_Args*/)
        {
            Player* l_TargetPlayer = GetShipyardCommandTarget(p_Handler);

            if (!l_TargetPlayer)
                return false;

            MS::Garrison::Manager* l_Garrison = l_TargetPlayer->GetGarrison();

            if (!l_Garrison->GetNextShipyardLevelEntry() || !l_Garrison->UpgradeShipyard(true))
            {
                p_Handler->PSendSysMessage("Shipyard not upgraded: %s.", l_Garrison->HasShipyard() ? "no higher shipyard level in the client data (GarrBuilding type 9)" : "there is no shipyard");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            p_Handler->PSendSysMessage("Shipyard upgraded to level %u.", l_Garrison->GetShipyardLevel());
            return true;
        }

        /// .shipyard spawn [all|table|foreman] [force] - place the Fleet Command Table and/or the shipyard foreman of
        /// the shipyard you stand in, at your position. Saved in the world DB, so every shipyard of that faction gets them.
        static bool HandleShipyardSpawn(ChatHandler* p_Handler, char const* p_Args)
        {
            Player* l_Player = p_Handler->GetSession() ? p_Handler->GetSession()->GetPlayer() : nullptr;

            if (!l_Player || !l_Player->IsInWorld())
                return false;

            uint32 l_MapID = l_Player->GetMapId();
            uint32 l_ForemanEntry = 0;

            if (l_MapID == MS::Garrison::ShipyardMapId::Alliance)
                l_ForemanEntry = MS::Garrison::ShipyardNPCs::ForemanAlliance;
            else if (l_MapID == MS::Garrison::ShipyardMapId::Horde)
                l_ForemanEntry = MS::Garrison::ShipyardNPCs::ForemanHorde;
            else
            {
                p_Handler->PSendSysMessage("Stand in a shipyard first (map %u Alliance / %u Horde, you are in map %u): build it with .shipyard create, then walk to its docks.",
                    uint32(MS::Garrison::ShipyardMapId::Alliance), uint32(MS::Garrison::ShipyardMapId::Horde), l_MapID);
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            std::string l_What = "all";
            bool l_Force = false;

            if (p_Args && *p_Args)
            {
                std::istringstream l_Stream(p_Args);
                std::string l_Word;

                while (l_Stream >> l_Word)
                {
                    if (l_Word == "force")
                        l_Force = true;
                    else
                        l_What = l_Word;
                }
            }

            bool l_SpawnTable   = l_What == "all" || l_What == "table";
            bool l_SpawnForeman = l_What == "all" || l_What == "foreman";

            if (!l_SpawnTable && !l_SpawnForeman)
            {
                p_Handler->SendSysMessage("Syntax: .shipyard spawn [all|table|foreman] [force]");
                p_Handler->SetSentErrorMessage(true);
                return false;
            }

            std::vector<std::pair<uint32, Position>> l_Spawns;
            Position l_Here;
            l_Player->GetPosition(&l_Here);

            if (l_SpawnTable)
                l_Spawns.push_back(std::make_pair(uint32(MS::Garrison::ShipyardNPCs::FleetCommandTable), l_Here));

            if (l_SpawnForeman)
            {
                Position l_Pos = l_Here;

                /// Next to the table, 3 yards on the right
                if (l_SpawnTable)
                {
                    float l_Angle = l_Here.GetOrientation() - float(M_PI) / 2.0f;
                    l_Pos.m_positionX += 3.0f * std::cos(l_Angle);
                    l_Pos.m_positionY += 3.0f * std::sin(l_Angle);

                    float l_Ground = l_Player->GetMap()->GetHeight(l_Player->GetPhaseMask(), l_Pos.m_positionX, l_Pos.m_positionY, l_Pos.m_positionZ + 2.0f);

                    if (l_Ground > INVALID_HEIGHT && std::fabs(l_Ground - l_Pos.m_positionZ) < 5.0f)
                        l_Pos.m_positionZ = l_Ground;
                }

                l_Spawns.push_back(std::make_pair(l_ForemanEntry, l_Pos));
            }

            /// Already placed: ask for "force" so a second copy is not added by mistake
            if (!l_Force)
            {
                for (auto const& l_Spawn : l_Spawns)
                {
                    Creature* l_Existing = l_Player->FindNearestCreature(l_Spawn.first, 500.0f);

                    if (l_Existing && l_Existing->GetDBTableGUIDLow())
                    {
                        p_Handler->PSendSysMessage("Creature %u is already spawned in this shipyard (guid %u, %.1f yards away). Remove it with .npc delete or add \"force\".",
                            l_Spawn.first, l_Existing->GetDBTableGUIDLow(), l_Player->GetDistance(l_Existing));
                        p_Handler->SetSentErrorMessage(true);
                        return false;
                    }
                }
            }

            uint64 l_PlayerGuid = l_Player->GetGUID();
            PreparedStatement* l_Statement = WorldDatabase.GetPreparedStatement(WORLD_SEL_MAX_CREATURE_GUID);

            AsyncQuery(WorldDatabase, l_Statement, [l_Spawns, l_PlayerGuid](PreparedQueryResult p_Result) -> void
            {
                if (!p_Result)
                    return;

                Player* l_Player = sObjectAccessor->FindPlayer(l_PlayerGuid);

                if (!l_Player || !l_Player->IsInWorld())
                    return;

                uint32 l_NextGuid = p_Result->Fetch()[0].GetUInt32() + 1;
                Map* l_Map = l_Player->GetMap();
                uint32 l_PhaseMask = l_Player->GetPhaseMgr().GetPhaseMaskForSpawn();
                ChatHandler l_Chat(l_Player->GetSession());

                for (auto const& l_Spawn : l_Spawns)
                {
                    /// The approximate copy summoned by the shipyard site (Garrison.Shipyard.AutoSpawnNPCs) goes away
                    std::list<Creature*> l_Summoned;
                    l_Player->GetCreatureListWithEntryInGrid(l_Summoned, l_Spawn.first, 500.0f);

                    for (Creature* l_Old : l_Summoned)
                    {
                        if (l_Old->isSummon() && !l_Old->GetDBTableGUIDLow())
                            l_Old->ToTempSummon()->UnSummon();
                    }

                    Position const& l_Pos = l_Spawn.second;
                    Creature* l_Creature = new Creature();

                    if (!l_Creature->Create(l_NextGuid++, l_Map, l_PhaseMask, l_Spawn.first, 0, 0, l_Pos.GetPositionX(), l_Pos.GetPositionY(), l_Pos.GetPositionZ(), l_Pos.GetOrientation()))
                    {
                        delete l_Creature;
                        l_Chat.PSendSysMessage("Creature %u could not be created (creature_template missing?).", l_Spawn.first);
                        continue;
                    }

                    l_Creature->SaveToDB(l_Map->GetId(), (1 << l_Map->GetSpawnMode()), l_PhaseMask);

                    uint32 l_DbGuid = l_Creature->GetDBTableGUIDLow();

                    if (!l_Creature->LoadCreatureFromDB(l_DbGuid, l_Map))
                    {
                        delete l_Creature;
                        continue;
                    }

                    sObjectMgr->AddCreatureToGrid(l_DbGuid, sObjectMgr->GetCreatureData(l_DbGuid));

                    /// No more approximate summons for this faction's shipyards
                    sGarrisonShipmentManager->AddShipyardDbSpawn(l_Map->GetId(), l_Spawn.first);

                    l_Chat.PSendSysMessage("Spawned creature %u (guid %u) in map %u at %.2f %.2f %.2f %.3f.", l_Spawn.first, l_DbGuid, l_Map->GetId(),
                        l_Pos.GetPositionX(), l_Pos.GetPositionY(), l_Pos.GetPositionZ(), l_Pos.GetOrientation());

                    TC_LOG_INFO("server.worldserver", "Garrison shipyard spawn: creature %u guid %u map %u spawnMask %u phaseMask %u position %.4f %.4f %.4f %.4f",
                        l_Spawn.first, l_DbGuid, l_Map->GetId(), uint32(1 << l_Map->GetSpawnMode()), l_PhaseMask,
                        l_Pos.GetPositionX(), l_Pos.GetPositionY(), l_Pos.GetPositionZ(), l_Pos.GetOrientation());
                }
            });

            return true;
        }
};

#ifndef __clang_analyzer__
void AddSC_garrison_commandscript()
{
    new garrison_commandscript();
}
#endif
#endif
