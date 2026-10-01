-- Shadowmoon Valley - third pass over the reported quests (tools/smv_audit/).
--
-- Every change below was traced to a concrete break in this database, the
-- source or the client data (build/bin/RelWithDebInfo/data/dbc).
--
-- 1. Hard Shell (36210) is a Gorgrond quest (Boneyard Gorgers), but Madari
--    (84372), the Shadowmoon fishing trainer, was also listed as its starter.
--    Players picked it up on the Shadowmoon coast and could not finish it.
--    The reference starter is only Rangari Erdanii (82610). Its uwow
--    prerequisite 36508 is NOT added: that quest's only starter (83569) has no
--    spawn here, so the prerequisite would lock Hard Shell for everybody.
--
-- 2. Shut 'er Down (35070): the Malfunctioning Resonance Crystal (81116, it
--    carries KillCredit2 81506) had no spawn at all. It goes where the
--    reference has it. Its template lists display 11686 (the invisible trigger
--    model) as modelid2 and CreatureTemplate::GetRandomValidModelId picks at
--    random, so the spawn pins the crystal display 56431.
--
-- 3. The Critical Path (34676/37183): objective 81488 'Flight to Talador
--    secured' is given by spell 164244 'Flight from Garrison to Talador'
--    (SpellEffect.dbc: effect 123 taxi path 4266 + effect 90 KILL_CREDIT 81488).
--    Dungar Longdrink (81103) casts it from SmartAI on gossip 16597 option 2,
--    but his AIName was empty, gossip_menu_id was 0 (so menu 16597 was never
--    shown) and the menu only had two options that did not match the SmartAI
--    option ids. The reference shows the option only once the quest is
--    complete, because retail marks 81488 optional (flag 0x4); this core only
--    honours 0x4 for item objectives (Player::CanCompleteQuest), so here the
--    option must be offered while the quest is still incomplete.
--    Option 0 becomes the real taxi option (GOSSIP_OPTION_TAXIVENDOR).
--
-- 4. Fun with Fungus (34784): retail credits 91062 through spell 166018
--    'Capturing' (effect 134 KILL_CREDIT2 91062), cast by clicking a Volatile
--    Spore (82328). The live objective had been turned into item 113192,
--    which the round-2 update then tied to a 50% drop - but 113 of the 177
--    spores (80018) are faction 35 and cannot be attacked, and the 82328 click
--    could not happen because npcflag lacked UNIT_NPC_FLAG_SPELLCLICK. The
--    objective goes back to 91062 (as in the LegionCore dump and uwow), the
--    spore becomes clickable while the quest is taken and despawns once
--    clicked, and the round-2 113192 loot is removed.
--
-- 5. Engorged Goren (34786): Crystalmaw Spitter (81157, 31 spawns) had
--    lootid 0, so half the goren in the Elodor Dig dropped nothing. Its uwow
--    loot is added (scale at 99.9%). uwow ships lootmode 0 on these rows,
--    which never matches here, so they use lootmode 1.
--
-- 6. The Clothes on Their Backs (36266): Shadowmoon Enslaver (76446) and
--    Shadowmoon Warrior (85068) had loot rows but lootid 0, so they dropped
--    nothing at all; Shadowmoon Voidclaw (74374) had neither (uwow: robe 20%).
--
-- 7. Slow and Steady (36240) needs 5 herbs at 7-8% and The Sting (34790) one
--    stinger at 13%. Both match the reference, but on this population that
--    is 60+ kills; raised to 35% and 40%.
--
-- 8. Proving Your Worth (36201) / Zangar Eel (36131): the two fishing pools
--    added by 2026_09_28_21 point at gameobject loot 6719/6720, which does not
--    exist, and the pool path (Player::SendLoot with LOOT_FISHINGHOLE) never
--    calls getFishLoot. Every cast within 20 yards of Madari or Mokugg came up
--    empty. Open water already uses fishing_loot_template 6719/6720, which
--    holds the quest fish at -100, so the pools are removed.
--
-- 9. The Secrets of Gorgrond (35556): 2026_09_28_21 put Bodrick Grey and a
--    Bounty Board next to the quest's ender in Gorgrond. The real starters
--    are in the garrison (Bodrick 81492 in 1158/1159/1331, boards 232397 and
--    232400), so both extra spawns are removed. Dungar's talk objective
--    already works; his menu is fixed by 3.
--
-- 10. Prerequisites from uwow, only where the prerequisite is obtainable AND
--    completable here: 34784 <- 34783, 34789 <- 34791, 37183 <- 36495 (all three
--    prerequisites are talk-to quests). All are Alliance-only (RequiredRaces
--    18875469). Left out on purpose: 34788 <- 34792 (The Traitor's True Name has
--    no working credit for any of its three objectives - Othaar's action lists
--    8007600-8007602 are missing) and 33533 <- 33256 (The Defense of Karabor's
--    only objective, 73772, has no credit source anywhere). Either would lock a
--    quest behind one that cannot be finished.
--
-- Pale Moonlight (35174) is fixed in C++ (draenor_shadowmoon_valley.cpp):
-- leaving the garrison reset the phase mask to 1 and Shadowmoon never put
-- phase 4 back.
-- --------------------------------------------------------------------------

START TRANSACTION;

-- 1. Hard Shell: Madari does not start it
DELETE FROM `creature_queststarter` WHERE `id`=84372 AND `quest`=36210;

-- 2. Shut 'er Down: the crystal
DELETE FROM `creature` WHERE `guid`=90040330;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`modelid`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`) VALUES
(90040330,81116,1116,6719,7167,1,65535,56431,1485.59,-2042.45,10.1931,4.55538,180,0,0);

-- 3. The Critical Path: Dungar Longdrink's flight menu
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=81103 AND `AIName`='';
UPDATE `creature_template` SET `gossip_menu_id`=16597 WHERE `entry`=81103 AND `gossip_menu_id`=0;

DELETE FROM `gossip_menu_option` WHERE `menu_id`=16597;
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES
(16597,0,2,'Show me where I can fly.',4,8192,0,0,0,0,''),
(16597,1,0,'Take me to Stormshield in Ashran.',1,1,0,0,0,0,''),
(16597,2,0,'Take me to my base in Talador.',1,1,0,0,0,0,''),
(16597,3,0,'I need of flight to the border of Nagrand.',1,1,0,0,0,0,''),
(16597,5,0,'I need to get to the Iron Docks immediately.',1,1,0,0,0,0,'');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16597;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16597,1,0,0,9,0,36624,0,0,0,0,'','Dungar Longdrink - Ashran flight while 36624 is taken'),
(15,16597,2,0,0,9,0,34676,0,0,0,0,'','Dungar Longdrink - Talador flight while 34676 is taken'),
(15,16597,2,0,1,9,0,37183,0,0,0,0,'','Dungar Longdrink - Talador flight while 37183 is taken'),
(15,16597,2,0,2,28,0,34676,0,0,0,0,'','Dungar Longdrink - Talador flight while 34676 is complete'),
(15,16597,2,0,3,28,0,37183,0,0,0,0,'','Dungar Longdrink - Talador flight while 37183 is complete'),
(15,16597,3,0,0,9,0,34674,0,0,0,0,'','Dungar Longdrink - Nagrand flight while 34674 is taken'),
(15,16597,3,0,1,9,0,37184,0,0,0,0,'','Dungar Longdrink - Nagrand flight while 37184 is taken'),
(15,16597,3,0,2,28,0,34674,0,0,0,0,'','Dungar Longdrink - Nagrand flight while 34674 is complete'),
(15,16597,3,0,3,28,0,37184,0,0,0,0,'','Dungar Longdrink - Nagrand flight while 37184 is complete'),
(15,16597,5,0,0,9,0,38257,0,0,0,0,'','Dungar Longdrink - Iron Docks flight while 38257 is taken'),
(15,16597,5,0,1,28,0,38257,0,0,0,0,'','Dungar Longdrink - Iron Docks flight while 38257 is complete');

-- 4. Fun with Fungus: click the spores
UPDATE `quest_template_objective` SET `Type`=0, `ObjectID`=91062 WHERE `ID`=273890 AND `QuestID`=34784;

UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=82328;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=82328 AND `SourceEntry`=166018;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,82328,166018,0,0,9,0,34784,0,0,0,0,'','Volatile Spore - spell click only with Fun with Fungus taken');

DELETE FROM `smart_scripts` WHERE `entryorguid`=82328 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(82328,0,2,0,73,0,100,0,0,0,0,0,41,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Volatile Spore - On spellclick - Despawn');

DELETE FROM `creature_loot_template` WHERE `entry` IN (80018,82328) AND `item`=113192;
UPDATE `creature_template` SET `lootid`=0 WHERE `entry` IN (80018,82328) AND `lootid`=`entry`;

-- 5. Engorged Goren: Crystalmaw Spitter loot
UPDATE `creature_template` SET `lootid`=81157 WHERE `entry`=81157 AND `lootid`=0;
DELETE FROM `creature_loot_template` WHERE `entry`=81157;
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(81157,112738,-99.8972,1,0,1,1,''),
(81157,106888,0.3872,1,0,1,1,''),
(81157,106889,0.0585,1,0,1,1,''),
(81157,106890,0.0181,1,0,1,1,''),
(81157,118336,0.001,1,0,1,1,'');

-- 6. The Clothes on Their Backs: Shadowmoon mobs that dropped nothing
UPDATE `creature_template` SET `lootid`=`entry` WHERE `entry` IN (76446,85068) AND `lootid`=0;

UPDATE `creature_template` SET `lootid`=74374 WHERE `entry`=74374 AND `lootid`=0;
DELETE FROM `creature_loot_template` WHERE `entry`=74374;
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(74374,115013,-20.2394,1,0,1,1,''),
(74374,111364,5.2231,1,0,1,1,''),
(74374,113478,5.1143,1,0,1,1,''),
(74374,111387,5.0054,1,0,1,1,''),
(74374,113327,1.5234,1,0,1,1,''),
(74374,113429,1.1425,1,0,1,1,''),
(74374,113381,1.1425,1,0,1,1,''),
(74374,113295,0.9249,1,0,1,1,''),
(74374,115278,0.4353,1,0,1,1,''),
(74374,113465,0.3808,1,0,1,1,''),
(74374,113321,0.3264,1,0,1,1,''),
(74374,109061,0.3264,1,0,1,1,''),
(74374,113328,0.2176,1,0,1,1,''),
(74374,115343,0.1088,1,0,1,1,''),
(74374,115281,0.0544,1,0,1,1,''),
(74374,114984,0.0544,1,0,1,1,''),
(74374,114877,0.0544,1,0,1,1,''),
(74374,113376,0.0544,1,0,1,1,'');

-- 7. Slow and Steady / The Sting drop rates
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-35 WHERE `item`=114986 AND `entry` IN (82323,82318);
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-40 WHERE `item`=113256 AND `entry`=82323;

-- 8. Fishing: remove the two empty pools
DELETE FROM `gameobject` WHERE `guid` IN (910000424,910000425);
DELETE FROM `gameobject_template` WHERE `entry` IN (230902,230903);

-- 9. The Secrets of Gorgrond: remove the misplaced starters
DELETE FROM `creature` WHERE `guid`=910000004 AND `id`=81492;
DELETE FROM `gameobject` WHERE `guid`=910000426 AND `id`=232398;

-- 10. Prerequisites
UPDATE `quest_template` SET `PrevQuestId`=34783 WHERE `Id`=34784 AND `PrevQuestId`=0;
UPDATE `quest_template` SET `PrevQuestId`=34791 WHERE `Id`=34789 AND `PrevQuestId`=0;
UPDATE `quest_template` SET `PrevQuestId`=36495 WHERE `Id`=37183 AND `PrevQuestId`=0;

COMMIT;
