-- Rollback for 2026_09_28_18_world_shadowmoon_33788_fiona.sql
--
-- 76265 had no SmartAI and none of the action lists existed, so this only has
-- to put AIName back the way it was.

START TRANSACTION;

DELETE FROM `smart_scripts` WHERE `entryorguid`=76265 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` BETWEEN 7626500 AND 7626506 AND `source_type`=9;

UPDATE `creature_template` SET `AIName`='' WHERE `entry`=76265;

COMMIT;
