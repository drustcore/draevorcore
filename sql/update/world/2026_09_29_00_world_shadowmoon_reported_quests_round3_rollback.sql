-- Rollback for 2026_09_29_00_world_shadowmoon_reported_quests_round3.sql
--
-- Puts every row back as it was before the update. Rows the update deleted are
-- re-inserted with their previous values (the fishing pools and Gorgrond
-- starters come from 2026_09_28_21, the spore loot from 2026_09_28_23).
-- --------------------------------------------------------------------------

START TRANSACTION;

-- 1. Hard Shell
DELETE FROM `creature_queststarter` WHERE `id`=84372 AND `quest`=36210;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (84372,36210);

-- 2. Shut 'er Down
DELETE FROM `creature` WHERE `guid`=90040330;

-- 3. The Critical Path
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=81103 AND `AIName`='SmartAI';
UPDATE `creature_template` SET `gossip_menu_id`=0 WHERE `entry`=81103 AND `gossip_menu_id`=16597;

DELETE FROM `gossip_menu_option` WHERE `menu_id`=16597;
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES
(16597,0,2,'Show me where I can fly.',0,0,0,0,0,0,''),
(16597,1,0,'Take me to my base in Talador.',1,0,0,0,0,0,'');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16597;

-- 4. Fun with Fungus
UPDATE `quest_template_objective` SET `Type`=1, `ObjectID`=113192 WHERE `ID`=273890 AND `QuestID`=34784;

UPDATE `creature_template` SET `npcflag`=`npcflag`&~16777216 WHERE `entry`=82328;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=82328 AND `SourceEntry`=166018;
DELETE FROM `smart_scripts` WHERE `entryorguid`=82328 AND `source_type`=0 AND `id`=2;

UPDATE `creature_template` SET `lootid`=`entry` WHERE `entry` IN (80018,82328) AND `lootid`=0;
DELETE FROM `creature_loot_template` WHERE `entry` IN (80018,82328) AND `item`=113192;
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(82328,113192,-50,1,0,1,1,'0'),
(80018,113192,-50,1,0,1,1,'0');

-- 5. Engorged Goren
UPDATE `creature_template` SET `lootid`=0 WHERE `entry`=81157 AND `lootid`=81157;
DELETE FROM `creature_loot_template` WHERE `entry`=81157;

-- 6. The Clothes on Their Backs
UPDATE `creature_template` SET `lootid`=0 WHERE `entry` IN (76446,85068,74374) AND `lootid`=`entry`;
DELETE FROM `creature_loot_template` WHERE `entry`=74374;

-- 7. Slow and Steady / The Sting
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-7 WHERE `item`=114986 AND `entry`=82323;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-8 WHERE `item`=114986 AND `entry`=82318;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-13 WHERE `item`=113256 AND `entry`=82323;

-- 8. Fishing pools
DELETE FROM `gameobject` WHERE `guid` IN (910000424,910000425);
DELETE FROM `gameobject_template` WHERE `entry` IN (230902,230903);
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`faction`,`flags`,`size`,`data0`,`data1`,`data2`,`data3`,`data4`) VALUES
(230902,25,6435,'Zangar Eel School',0,0,1,4,6720,3,5,1628),
(230903,25,6435,'Shadow Sturgeon School',0,0,1,4,6719,3,5,1628);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`animprogress`,`state`) VALUES
(910000424,230902,1116,6720,7055,1,65535,5209.10,4103.60,2.92917,3.32645,120,100,1),
(910000425,230903,1116,6719,7173,1,65535,2371.50,461.00,0.248349,4.18209,120,100,1);

-- 9. The Secrets of Gorgrond
DELETE FROM `creature` WHERE `guid`=910000004;
DELETE FROM `gameobject` WHERE `guid`=910000426;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(910000004,81492,1116,6721,7153,1,1,6468.90,-168.20,120.155,2.60912,300,0);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`animprogress`,`state`) VALUES
(910000426,232398,1116,6721,7153,1,1,6466.10,-171.40,120.155,0,0,255,1);

-- 10. Prerequisites
UPDATE `quest_template` SET `PrevQuestId`=0 WHERE `Id`=34784 AND `PrevQuestId`=34783;
UPDATE `quest_template` SET `PrevQuestId`=0 WHERE `Id`=34789 AND `PrevQuestId`=34791;
UPDATE `quest_template` SET `PrevQuestId`=0 WHERE `Id`=37183 AND `PrevQuestId`=36495;

COMMIT;
