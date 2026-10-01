-- Rollback of 2026_09_30_21_world_zero_xuks_given_credit.sql
DELETE FROM `smart_scripts` WHERE (`entryorguid`=84748 AND `source_type`=0 AND `id`=2) OR (`entryorguid`=85980 AND `source_type`=0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=85980 AND `SourceId`=0;
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=85980 AND `AIName`='SmartAI';
