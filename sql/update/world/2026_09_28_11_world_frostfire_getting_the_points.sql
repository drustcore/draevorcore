-- Frostfire Ridge - Getting the Points (34093): nothing could drop "Barbed Thunderlord Spear" (109056 x5).
-- The source is the chest GO 230858 (uwow: type 3, lock 43, loot 230858 -> 109056 at -100%, flags 4 =
-- only usable with the quest), but this DB had neither the template nor the loot, and no reference has
-- spawns. Wowhead lists 20 spawns in Frostfire Ridge (object=230858, g_mapperData zone 6720):
--   82.4,68.6 82.5,68.6 82.6,64.7 83.1,65.7 83.9,67.4 83.9,67.5 84.0,68.6 84.3,70.8 84.5,67.9 84.6,64.8
--   85.0,64.1 85.2,65.5 85.4,67.2 85.5,67.1 85.8,64.4 85.8,67.8 86.0,71.8 86.3,66.4 86.4,64.7 86.5,64.7
-- Converted with WorldMapArea 941 (left 7506.25, right 1391.67, top 8275, bottom 4197.92); 16 of 20 land
-- inside the quest's objective POI polygon, the rest on its edge. Z = terrain height from the server's own
-- .map files (tools/garrison_audit/fix_2026_09_25/heights; navmesh agrees within 1.7 yd, no WMO above).
-- Wowhead's 0.1% grid is ~4 yd here, so positions are approximate. Template fields from uwow except the
-- name (uwow's is a garbled translation; Wowhead enUS name used). phaseMask 1 / 120 s like the 21 GOs
-- already spawned in this valley.
DELETE FROM `gameobject_template` WHERE `entry`=230858;
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`faction`,`flags`,`size`,`questItem1`,`data0`,`data1`,`AIName`,`ScriptName`,`BuildVerified`) VALUES
(230858,3,14562,'Barbed Thunderlord Spear','questinteract','','',0,4,1,109056,43,230858,'','',19116);

DELETE FROM `gameobject_loot_template` WHERE `entry`=230858;
INSERT INTO `gameobject_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(230858,109056,-100,1,0,1,1,'');

DELETE FROM `gameobject` WHERE `id`=230858;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`isActive`,`custom_flags`) VALUES
(90040300,230858,1116,6720,0,1,1,0,0,5478.12,2467.84,174.92,0,0,0,0,0,120,255,1,0,0),
(90040301,230858,1116,6720,0,1,1,0,0,5478.12,2461.72,173.55,0,0,0,0,0,120,255,1,0,0),
(90040302,230858,1116,6720,0,1,1,0,0,5637.13,2455.61,177.49,0,0,0,0,0,120,255,1,0,0),
(90040303,230858,1116,6720,0,1,1,0,0,5596.36,2425.03,176.93,0,0,0,0,0,120,255,1,0,0),
(90040304,230858,1116,6720,0,1,1,0,0,5527.05,2376.12,165.03,0,0,0,0,0,120,255,1,0,0),
(90040305,230858,1116,6720,0,1,1,0,0,5522.97,2376.12,163.48,0,0,0,0,0,120,255,1,0,0),
(90040306,230858,1116,6720,0,1,1,0,0,5478.12,2370.00,150.86,0,0,0,0,0,120,255,1,0,0),
(90040307,230858,1116,6720,0,1,1,0,0,5388.43,2351.66,138.68,0,0,0,0,0,120,255,1,0,0),
(90040308,230858,1116,6720,0,1,1,0,0,5506.66,2339.43,156.99,0,0,0,0,0,120,255,1,0,0),
(90040309,230858,1116,6720,0,1,1,0,0,5633.05,2333.32,195.49,0,0,0,0,0,120,255,1,0,0),
(90040310,230858,1116,6720,0,1,1,0,0,5661.59,2308.86,197.84,0,0,0,0,0,120,255,1,0,0),
(90040311,230858,1116,6720,0,1,1,0,0,5604.51,2296.63,195.88,0,0,0,0,0,120,255,1,0,0),
(90040312,230858,1116,6720,0,1,1,0,0,5535.20,2284.40,180.18,0,0,0,0,0,120,255,1,0,0),
(90040313,230858,1116,6720,0,1,1,0,0,5539.28,2278.28,181.74,0,0,0,0,0,120,255,1,0,0),
(90040314,230858,1116,6720,0,1,1,0,0,5649.36,2259.94,197.87,0,0,0,0,0,120,255,1,0,0),
(90040315,230858,1116,6720,0,1,1,0,0,5510.74,2259.94,173.52,0,0,0,0,0,120,255,1,0,0),
(90040316,230858,1116,6720,0,1,1,0,0,5347.66,2247.71,140.12,0,0,0,0,0,120,255,1,0,0),
(90040317,230858,1116,6720,0,1,1,0,0,5567.82,2229.37,196.96,0,0,0,0,0,120,255,1,0,0),
(90040318,230858,1116,6720,0,1,1,0,0,5637.13,2223.25,195.60,0,0,0,0,0,120,255,1,0,0),
(90040319,230858,1116,6720,0,1,1,0,0,5637.13,2217.14,195.51,0,0,0,0,0,120,255,1,0,0);
