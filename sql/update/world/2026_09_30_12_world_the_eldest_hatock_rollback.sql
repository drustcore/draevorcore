-- Rollback of 2026_09_30_12_world_the_eldest_hatock.sql
DELETE FROM `creature_text` WHERE `entry`=74006 AND `groupid`=2;
DELETE FROM `smart_scripts` WHERE (`entryorguid`=74006 AND `source_type`=0 AND `id` IN (2,3)) OR (`entryorguid`=7400600 AND `source_type`=9);
UPDATE `creature_template` SET `unit_flags`=`unit_flags` | 768 WHERE `entry`=74006;
DELETE FROM `smart_scripts` WHERE `entryorguid`=70863 AND `source_type`=0 AND `id`=6;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES (70863,0,6,0,25,0,100,0,0,0,0,0,18,33024,0,0,0,0,0,1,0,0,0,0,0,0,0,'Груллок - Set Unit Flags');
