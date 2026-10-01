-- Rollback of 2026_09_30_18_world_plant_pruning_seedpriests.sql
UPDATE `creature_template` SET `unit_flags`=536904448, `unit_flags2`=33556481 WHERE `entry`=81721 AND `unit_flags`=32768 AND `unit_flags2`=33556480;
UPDATE `creature_template_addon` SET `auras`='159474' WHERE `entry`=81721 AND `auras`='';
UPDATE `creature` SET `unit_flags`=526336 WHERE `id`=81769 AND `guid` IN (1444151,1444153,1444154,1444156,1444161,1444163,1444164,1444165,1444167,1444171,1444174,1445935) AND `unit_flags`=0;
