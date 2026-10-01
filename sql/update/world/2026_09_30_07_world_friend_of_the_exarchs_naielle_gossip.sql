-- Shadowmoon Valley - Friend of the Exarchs (34788): "clicking the followers does nothing".
--
-- The three candidates at Karabor (Apprentice Artificer Andren 82489, Rangari Chel 82491, Vindicator Onaala 82492,
-- spawned as in the reference) are the garrison follower entries; their ScriptName npc_follower_generic_script
-- (GarrisonNPC.cpp) swallows the gossip hello outside a garrison building, so they are not what the player clicks.
-- The choice is Exarch Naielle's (80079) gossip menu 17120 ("Rangari Chel will be my follower." ...,
-- 2026_09_28_19 / 2026_09_30_04), and two things kept it from ever showing:
--
-- 1) The reference has a Naielle standing right in front of the three candidates (LegionCore 353349, same phase
--    2554 as them, 1489.21 -1917.43 67.5545); here she was missing, the two spawns are 200+ yd away.
-- 2) Both existing Naielle spawns have creature.npcflag 2 (questgiver). A non-zero spawn npcflag replaces the
--    template's (ObjectMgr::ChooseCreatureFlags), so the template's gossip bit (npcflag 3) was dropped and the menu
--    never opened. Same pattern as 2026_09_30_06 (questgiver bit), here for the gossip bit: 13 spawns of 9 entries
--    whose template has UNIT_NPC_FLAG_GOSSIP and a gossip menu with options lose it through the spawn override,
--    3 of them in Draenor - both Naielles and Exarch Maladaar (88972, Speaker for the Dead 34789). The gossip bit
--    is added to those rows; their other override bits stay.
--
-- Rollback: 2026_09_30_07_world_friend_of_the_exarchs_naielle_gossip_rollback.sql

DELETE FROM `creature` WHERE `guid`=90040466;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040466,80079,1116,6719,7120,1,65535,0,0,0,0,1489.21,-1917.43,67.5545,4.68918,120,0,0,0,0,0,0,0,0,0,0,0,0,0);

UPDATE `creature` SET `npcflag` = `npcflag` | 1
 WHERE `guid` IN (70159,188602,188603,189109,189190,198102,212081,251925,266028,1431316,1431560,10546112,10616130)
   AND `npcflag` <> 0 AND (`npcflag` & 1) = 0;
