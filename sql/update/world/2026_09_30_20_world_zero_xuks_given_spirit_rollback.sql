-- Rollback of 2026_09_30_20_world_zero_xuks_given_spirit.sql
UPDATE `creature` SET `unit_flags`=33554432 WHERE `guid`=1444511 AND `id`=85980 AND `unit_flags`=0;
