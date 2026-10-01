-- Shadowmoon Valley - quest 35552 'Trust No One'.
--
-- Objective 82925 'Find the Hideout' is credited by 231017 'Infiltrator Spy'
-- on out-of-combat line of sight, which was added along with the template in
-- 2026_09_28_17_world_shadowmoon_reported_quests.sql. That script can only
-- ever run if the creature is actually standing in the world, and there was
-- no spawn for it at all, so the objective was impossible to complete.
--
-- The position is the one the retail data has for this creature, and it is
-- already on this core's map: 1116, zone 6719, area 7120 - the same zone the
-- exarchs stand in (80079 has a spawn in 6719/7120). It sits between the two
-- 80079 spawns, so it is in the same area as the quest giver.
--
-- Only the columns that are known are listed; the rest keep their defaults.
-- --------------------------------------------------------------------------

START TRANSACTION;

DELETE FROM `creature` WHERE `guid`=910000003;

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(910000003,231017,1116,6719,7120,1,1,1551.31,-1837.58,52.261,3.52663,300,0);

COMMIT;
