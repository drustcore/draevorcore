-- Rollback of 2026_09_30_22_world_old_friends_durotan_trigger.sql
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=81733 AND `SourceId`=0;
