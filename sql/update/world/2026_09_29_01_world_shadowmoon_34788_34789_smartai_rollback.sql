-- Rollback for 2026_09_29_01_world_shadowmoon_34788_34789_smartai.sql
-- None of the rows it adds existed before, and both AINames were empty.
-- --------------------------------------------------------------------------

START TRANSACTION;

UPDATE `creature_template` SET `AIName`='' WHERE `entry` IN (80079,82545) AND `AIName`='SmartAI';

DELETE FROM `waypoints` WHERE `entry` IN (82543,82545);
DELETE FROM `smart_scripts` WHERE `entryorguid`=8254500 AND `source_type`=9;
DELETE FROM `creature_summon_groups` WHERE `summonerId`=82545 AND `summonerType`=0;

COMMIT;
