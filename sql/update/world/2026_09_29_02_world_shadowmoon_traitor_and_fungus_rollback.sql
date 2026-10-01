-- Rollback for 2026_09_29_02_world_shadowmoon_traitor_and_fungus.sql
-- None of the Othaar/Socrethar rows existed before; Socrethar's AIName was empty
-- and its second line sat in group 0 as id 1; the spore despawned with no delay.
-- --------------------------------------------------------------------------

START TRANSACTION;

UPDATE `smart_scripts` SET `action_param1`=0, `comment`='Volatile Spore - On spellclick - Despawn'
  WHERE `entryorguid`=82328 AND `source_type`=0 AND `id`=2 AND `action_type`=41;
UPDATE `creature_template` SET `faction`=2731 WHERE `entry`=82328 AND `faction`=35;

DELETE FROM `creature` WHERE `guid`=90040331;
DELETE FROM `waypoints` WHERE `entry`=80076;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=80076 AND `SourceId`=0;
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid` IN (8007600,8007601,8007602,8262500);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=82625;

UPDATE `creature_template` SET `AIName`='' WHERE `entry`=82625 AND `AIName`='SmartAI';

UPDATE `creature_text` SET `groupid`=0, `id`=1 WHERE `entry`=82625 AND `groupid`=1 AND `id`=0;

COMMIT;
