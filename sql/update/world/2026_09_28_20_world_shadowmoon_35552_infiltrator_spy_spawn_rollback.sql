-- Rollback for 2026_09_28_20_world_shadowmoon_35552_infiltrator_spy_spawn.sql

START TRANSACTION;

DELETE FROM `creature` WHERE `guid`=910000003;

COMMIT;
