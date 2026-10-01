-- Rollback for 2026_09_28_08 (rows dumped before the fix).
DELETE FROM `creature` WHERE `guid`=90040300 AND `id`=84928;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8229800 AND `source_type`=9;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=82298;
REPLACE INTO `quest_template_objective` VALUES (274033,35746,0,0,82273,3,0,0,'Iron Demolishers destroyed','',1);
REPLACE INTO `creature_template` VALUES (82298,0,0,53699,0,0,0,'Iron Demolisher','','','questinteract',0,1,1,5,4,35,0,0,1,1.14286,1.14286,1,0,0,1,2000,2000,1,1,1,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'',0,3,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,'',19116);
