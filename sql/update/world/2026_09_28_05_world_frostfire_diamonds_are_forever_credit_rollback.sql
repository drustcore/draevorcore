DELETE FROM `quest_start_scripts` WHERE `id`=36380;

UPDATE `quest_template` SET `PrevQuestId`=0, `StartScript`=0, `OfferRewardText`=NULL WHERE `Id`=36380;

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040100,85322,1116,6720,6720,1,65535,0,0,0,0,5976.26,6278.61,49.621,0,120,0,0,1,0,0,0,0,0,0,0,0,0,0);
