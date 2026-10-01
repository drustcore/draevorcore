-- Rollback of 2026_09_30_09_world_reported_quests_batch2.sql
DELETE FROM `creature` WHERE `guid` BETWEEN 90040467 AND 90040473;
DELETE FROM `quest_template` WHERE `Id`=36940;
DELETE FROM `creature_questender` WHERE `quest`=36940;
DELETE FROM `quest_poi` WHERE `QuestID`=36940;
DELETE FROM `quest_poi_points` WHERE `questId`=36940;
UPDATE `creature` SET `id`=86156 WHERE `guid`=1444511 AND `id`=85980;
UPDATE `creature` SET `phaseMask`=2 WHERE `guid` IN (610112832,610112833);
UPDATE `creature_template` SET `faction`=14, `unit_flags`=`unit_flags`&~0x300 WHERE `entry`=81699;
DELETE FROM `smart_scripts` WHERE `entryorguid`=81704 AND `source_type`=0 AND `id`=2;
UPDATE `creature_template` SET `AIName`='' WHERE `entry` IN (77539,77702,77703);
UPDATE `creature_template` SET `ScriptName`='shadowmoon_burial_grounds_creature_exhumer', `faction`=16 WHERE `entry`=77702;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (77539,77702,77703,80472) AND `source_type`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=156101;
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=80472;
UPDATE `creature` SET `spawntimesecs`=7200 WHERE `id`=80472;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (80472,80323);
