-- Rollback of 2026_09_30_25_world_supply_recovery_turn_in.sql
DELETE FROM `creature_questender` WHERE `id`=80339 AND `quest`=34977;
