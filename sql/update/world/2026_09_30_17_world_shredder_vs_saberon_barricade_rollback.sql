-- Rollback of 2026_09_30_17_world_shredder_vs_saberon_barricade.sql
UPDATE `gameobject_template` SET `data0`=2207, `AIName`='' WHERE `entry`=235381 AND `data0`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=235381 AND `source_type`=1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=235381 AND `SourceId`=1;
