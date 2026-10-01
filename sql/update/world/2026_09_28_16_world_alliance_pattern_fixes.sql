-- Alliance WoD content - the defect classes already fixed on the Horde side, looked for on the Alliance side
-- (tools/alliance_audit/pattern_scan.py -> pattern_scan_result.txt; report tools/alliance_audit/fix_2026_09_28b/FIX_REPORT.md).
-- Every row touched belongs to Alliance-only quests / NPCs / objects (pattern_scan marks them "alliance-only":
-- not a giver, ender or objective of any quest Horde can take, not on a Horde garrison map or plot).

-- 1. 85 Alliance quests had RequiredRaces 0, so a Horde character who reached the Alliance giver could take them
--    (Nagrand and Ashran Alliance story lines, Alliance stable training, Alliance garrison campaign). uwow AND world
--    both restrict every one of them to the Alliance (18875469) - same rule as 2026_09_24_03 used for the Horde side.
--    The code only ever hands them out on the Alliance side (AStables.cpp Fanny/Keegan lists; Horde uses
--    HStables.cpp Sage Paluna/Tormak with other IDs); no Horde character has one except a GM-added 36167 on a test char.
UPDATE `quest_template` SET `RequiredRaces`=18875469 WHERE `RequiredRaces`=0 AND `Id` IN (34029,34030,34281,34284,34285,34596,34675,34678,34682,34716,34718,34719,34746,34769,34951,35059,35060,35062,35148,35169,35264,35332,35638,35639,35689,35837,35871,35872,36123,36125,36127,36133,36134,36164,36167,36914,36916,36972,36976,36977,36978,36979,36980,36981,36982,36984,36988,36989,36990,36991,36992,36993,36994,36998,36999,37000,37001,37002,37003,37004,37007,37008,37009,37010,37011,37012,37013,37015,37016,37017,37018,37019,37020,37021,37022,37023,37024,37025,37026,37027,37028,37092,37121,37122,37184);

-- 2. Glirin (85130, Gorgrond Alliance giver): two SmartAI rows identical to uwow (greeting line, line on reward of 35650)
--    never ran because AIName was empty. Cosmetic.
--    (Dark Iron Down 35208 is NOT touched: its ender 81600 has no spawn, but the other Burrian Coalpart 81601 stands at the
--    same spot and also ends it - spawning 81600 would stack two copies.)
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=85130 AND `AIName`='';

-- 3. Item objectives with no drop source (uwow has one each; quest-only chances, so nobody without the quest loots them):
--    Gloomshade Game Hunter (33461) item 111888 from 74176 (22 spawns, lootid was 0);
--    Lunarblossom (34836) item 111937 from GO 230901 (its loot id pointed at an empty loot 53067);
--    Chains of Iron (35702) item 112680 from GO 231775 (no loot id, no spawn - spawn from uwow, phaseMask 1 like the area).
UPDATE `creature_template` SET `lootid`=74176 WHERE `entry`=74176 AND `lootid`=0;
DELETE FROM `creature_loot_template` WHERE `entry`=74176 AND `item`=111888;
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES (74176,111888,-82.562,1,0,1,1,'');
UPDATE `gameobject_template` SET `data1`=230901 WHERE `entry`=230901;
UPDATE `gameobject_template` SET `data1`=231775 WHERE `entry`=231775;
-- its name was a double-encoded French 'Coeur du magnaron' (uwow: Russian) - the object is the Heart of the Magnaron
UPDATE `gameobject_template` SET `name`='Heart of the Magnaron' WHERE `entry`=231775;
DELETE FROM `gameobject_loot_template` WHERE `entry` IN (230901,231775);
INSERT INTO `gameobject_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(230901,111937,-100,1,0,1,1,''),
(231775,112680,-100,1,0,1,1,'');

-- 4. Quest objects with no spawn (uwow positions; phaseMask 65535 like the live objects around them, 1 for Gorgrond):
--    Orders, Commander? (35286) - Drafting Table; Chains of Iron (35702) - the chest from #3.
--    (From Over the Walls 33464 is left out: nothing grants that quest, live or uwow, so its hooks would not help.)
DELETE FROM `gameobject` WHERE `guid` BETWEEN 90040320 AND 90040325 AND `id` IN (231775,232089);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`isActive`,`custom_flags`) VALUES
(90040320,231775,1116,6721,7205,1,1,0,0,7199.96,999.779,40.3091,2.5874,0,0,0,0,60,255,1,0,0),
(90040325,232089,1116,6722,7198,1,65535,0,0,-1074.85,2275.56,6.47496,5.75792,0,0,0,0,180,255,1,0,0);

-- 5. Spell-click objectives the client could not click (no UNIT_NPC_FLAG_SPELLCLICK; uwow adds it with add_npc_flag,
--    this core does not). The click spell is the credit: Supply Recovery (34977) 186635 kills the Iron Horde Shipment
--    (kill credit 80957); THAELIN! (35140) 163917 hits the Baby Goren, whose SmartAI gives credit 81255. Clicking is
--    limited to characters on the quest, so for everyone else - Horde included - they behave exactly as before.
UPDATE `creature_template` SET `npcflag`=`npcflag`|0x01000000 WHERE `entry` IN (80957,81255);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (80957,81255);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,80957,186635,0,0,9,0,34977,0,0,0,0,'','Iron Horde Shipment - spell click only with Supply Recovery taken'),
(18,81255,163917,0,0,9,0,35140,0,0,0,0,'','Baby Goren - spell click only with THAELIN! taken');

-- 6. POI blobs of Alliance quests linked to the wrong objective (tools/alliance_audit/poi_fix_gen.py, 93 quests).
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33059 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33066 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33066 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33070 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33070 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33074 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=7 WHERE `QuestID`=33075 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33076 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33076 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33078 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33078 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=33078 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=33080 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33080 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33080 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=5 WHERE `QuestID`=33080 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33081 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33115 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33115 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33116 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33150 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33150 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33154 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33154 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33154 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33154 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33154 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33154 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=15 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=16 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=17 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=18 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=19 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=20 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=21 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=22 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=23 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=24 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=25 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=26 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=27 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33154 AND `BlobIndex`=28 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=5 WHERE `QuestID`=33263 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=33263 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=6 WHERE `QuestID`=33263 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33263 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=9 WHERE `QuestID`=33263 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33263 AND `BlobIndex`=7 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=7 WHERE `QuestID`=33263 AND `BlobIndex`=8 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=4 WHERE `QuestID`=33263 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=8 WHERE `QuestID`=33263 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33419 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33419 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33419 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33419 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33461 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33461 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33463 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33787 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33787 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=33787 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33788 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33788 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33837 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33837 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33840 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33958 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34054 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34055 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34076 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34076 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=34090 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34090 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34091 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34091 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34097 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34154 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34281 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34285 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34285 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34496 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34496 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34504 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34558 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34558 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34678 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34678 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34718 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34718 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34728 AND `BlobIndex`=0 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34728 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34746 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34769 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34773 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34777 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34779 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34779 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34779 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34780 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34780 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34789 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34792 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34792 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34802 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34802 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34802 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34802 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34802 AND `BlobIndex`=7 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34802 AND `BlobIndex`=8 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34802 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34847 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34847 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34910 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34910 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34912 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34913 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34913 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34957 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34976 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34976 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=34976 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34979 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34979 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35006 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35006 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=5 WHERE `QuestID`=35032 AND `BlobIndex`=1 AND `ObjectiveIndex`=2;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35032 AND `BlobIndex`=2 AND `ObjectiveIndex`=5;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35033 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35050 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35050 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35055 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35093 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35168 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35168 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35168 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35168 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35168 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35168 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35213 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35213 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35236 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35286 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35329 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35482 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35482 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=35702 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36023 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36048 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36123 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36123 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36127 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36127 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=36127 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=4 WHERE `QuestID`=36127 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=5 WHERE `QuestID`=36127 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36134 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36164 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36164 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36167 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36168 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=36168 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=7 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=8 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=15 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36177 AND `BlobIndex`=16 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36192 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36209 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=5 WHERE `QuestID`=36209 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36209 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=36209 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36223 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=18 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=19 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=20 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=21 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=22 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=23 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36271 AND `BlobIndex`=24 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=17 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=18 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=19 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=20 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=21 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=22 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36272 AND `BlobIndex`=23 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=16 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=17 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=18 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=19 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=20 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=21 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36274 AND `BlobIndex`=22 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36287 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36423 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36423 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36423 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36423 AND `BlobIndex`=7 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36423 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36423 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36423 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=36423 AND `BlobIndex`=15 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36575 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36576 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36641 AND `BlobIndex`=6 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36641 AND `BlobIndex`=7 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36641 AND `BlobIndex`=8 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36642 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36642 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36642 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36642 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36642 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36642 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36643 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36643 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36643 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36643 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36643 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36643 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36644 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36644 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36644 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36644 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36644 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36644 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36645 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36645 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36645 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36645 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36645 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36645 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36646 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36646 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36646 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36646 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36646 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36646 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36647 AND `BlobIndex`=9 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36647 AND `BlobIndex`=10 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36647 AND `BlobIndex`=11 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36647 AND `BlobIndex`=12 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36647 AND `BlobIndex`=13 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=36647 AND `BlobIndex`=14 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=37852 AND `BlobIndex`=8 AND `ObjectiveIndex`=0;
