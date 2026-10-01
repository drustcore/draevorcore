-- Shadowmoon Valley - second pass over the reported quests.
--
-- Every remaining objective was walked against what the world can actually
-- reach. Three real breaks turned up; the rest of the list was already sound.
--
-- 1. Quest 34784 'Fun with Fungus' wants 12x item 113192 'Volatile Spore'. No
--    loot table in the database held that item at all, and retail has no row
--    for it either. Shadowmoon does have two creatures literally named
--    'Volatile Spore' - 82328 with 64 spawns and 80018 with 113 - but both had
--    lootid=0, so they drop nothing whatsoever. They now roll their own loot
--    id, which is the Entry==lootid convention the rest of the zone uses.
--
-- 2. Quests 36131 (Zangar Eel) and 36201 (Shadow Sturgeon) are fishing quests.
--    Retail's fishing_loot_template rows did survive - 6720 holds 114625 and
--    6719 holds 114876 - but both carry ChanceOrQuestChance=-100, which this
--    core reads as 'never drop'. That alone killed the quests, and on top of it
--    not one fishing pool in the zone referenced 6719 or 6720, so even a
--    positive chance could never fire. The two rows are enabled and two pool
--    templates are added, each spawned beside the fishing quest giver that hands
--    out its quest: 79896 Mokugg Lagerpounder for the eel, 84372 Madari for the
--    sturgeon. displayId 6435 is the fish-school model every other Shadowmoon
--    pool already uses, and the pools sit ~6m off the giver in open water.
--
-- 3. Quest 35556 'The Secrets of Gorgrond' had no reachable starter anywhere in
--    Shadowmoon. Bodrick Grey (81492) exists only in maps 1158/1159/1331, and
--    the alternate starter - Bounty Board 232398 - had no spawn in the entire
--    database. The rest of the quest was fine: the objective is talking to
--    Dungar Longdrink (3 spawns in 1116) and the turn-in is Yrel (80978), so
--    only the two starters were missing. Both go next to Yrel in 1116 zone 6721
--    area 7153, with his phaseMask.
-- --------------------------------------------------------------------------

-- ---------------------------------------------------------------------------
-- SUPERSEDED IN PART by 2026_09_28_23_world_shadowmoon_round2_corrections.sql.
--
-- Two statements below were written on a wrong reading of the loot tables and
-- 23 puts them right; 21 is left as applied for the record:
--   * the two fishing_loot_template UPDATEs. Negative ChanceOrQuestChance does
--     not disable a row, it marks a quest drop (LootMgr.h:126), so -100 meant
--     'always, quest only'. 23 restores -100. The pools added here are the part
--     that actually fixed quests 36131 and 36201.
--   * the 113192 rows, inserted here as +50. 23 flips them to -50 so the spore
--     behaves like every other Shadowmoon quest drop.
-- The Bodrick Grey, Bounty Board and fishing pool spawns below are all correct
-- and are not touched by 23.
-- ---------------------------------------------------------------------------

START TRANSACTION;

-- ---------------------------------------------------------------------------
-- 1. quest 34784 'Fun with Fungus' - item 113192 'Volatile Spore'
-- ---------------------------------------------------------------------------

UPDATE `creature_template` SET `lootid`=82328 WHERE `entry`=82328 AND `lootid`=0;
UPDATE `creature_template` SET `lootid`=80018 WHERE `entry`=80018 AND `lootid`=0;

DELETE FROM `creature_loot_template` WHERE `Entry`=82328 AND `Item`=113192;
DELETE FROM `creature_loot_template` WHERE `Entry`=80018 AND `Item`=113192;

INSERT INTO `creature_loot_template` (`Entry`,`Item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(82328,113192,50,1,0,1,1,0),
(80018,113192,50,1,0,1,1,0);

-- ---------------------------------------------------------------------------
-- 2. quests 36131 / 36201 - enable the retail fishing loot and add the pools
-- ---------------------------------------------------------------------------

UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=50 WHERE `Entry`=6720 AND `Item`=114625;
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=50 WHERE `Entry`=6719 AND `Item`=114876;

DELETE FROM `gameobject` WHERE `guid` IN (910000424,910000425);
DELETE FROM `gameobject_template` WHERE `entry` IN (230902,230903);

INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`faction`,`flags`,`size`,`data0`,`data1`,`data2`,`data3`,`data4`) VALUES
(230902,25,6435,'Zangar Eel School',0,0,1,4,6720,3,5,1628),
(230903,25,6435,'Shadow Sturgeon School',0,0,1,4,6719,3,5,1628);

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`animprogress`,`state`) VALUES
(910000424,230902,1116,6720,7055,1,65535,5209.10,4103.60,2.92917,3.32645,120,100,1),
(910000425,230903,1116,6719,7173,1,65535,2371.50,461.00,0.248349,4.18209,120,100,1);

-- ---------------------------------------------------------------------------
-- 3. quest 35556 - starters that never existed in Shadowmoon
-- ---------------------------------------------------------------------------

DELETE FROM `creature` WHERE `guid`=910000004;
DELETE FROM `gameobject` WHERE `guid`=910000426;

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(910000004,81492,1116,6721,7153,1,1,6468.90,-168.20,120.155,2.60912,300,0);

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`animprogress`,`state`) VALUES
(910000426,232398,1116,6721,7153,1,1,6466.10,-171.40,120.155,0,0,255,1);

COMMIT;
