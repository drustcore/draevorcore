-- Player bug report, second pass (Discord #bug-reports, TigerFist 16:01 - this time with a description per quest).
-- 2026_09_30_09 fixed what the quest data alone showed; the descriptions point at these further breaks:
--
--  * Gar'mak Bladetwist (35763) "kill npc don't get credit": the Gar'mak players kill is 82458 (map 1190, next to the
--    turn-in), the objective wants 82918. 82458 gets KillCredit1 82918, and the extra 82918 that 2026_09_30_09 spawned
--    3 yd away is removed again.
--  * Burn Them Down (34073) "one of objectives is high lvl elite npc": the West Incubator Cage 77702 was rank 1, level 102
--    (the North/South cages are level 1, rank 0). Same as its siblings now.
--  * The Eldest (32795) "can't attack npc": Grulloc 70863 sets IMMUNE_TO_PC on every reset and only Ga'nar's scene was
--    meant to lift it - but Ga'nar's gossip menu 15742 had no option and his path 70941 does not exist, so the scene
--    never started. Ga'nar gets the option (while the quest is taken); choosing it signals Grulloc (data 1), who drops
--    the immunity. Killing Grulloc already credits Hatock too (his death credit to his threat list); talking to Ga'nar
--    already credits 'Confront Hatock' (TALKTO).
--  * Ambassador to the Ancient (33685) "npc is enemy and do nothing": the objective is 'talk to Birchus' (kill credit
--    81723), but the 81723 spawn has no gossip or script, and the questgiver Birchus 82302 stands on the same spot.
--    Speaking to 82302 while on the quest now gives the credit, and the non-functional 81723 double is removed.
--  * Plant Pruning (33689) "objective npcs throw player to the sky": Primal Growth 81769 (kill credit for the objective)
--    casts Swipe 154828 when a player comes close - knock-back values 100/100, scaled here into a launch. That cast is
--    removed; Hurl Seed stays.
--  * Zero Xuks Given (35247) "don't get credit": Bony Xuk's credit (171501 scene + kill credit 84748) runs from his gossip
--    menu 16886, which had no option at all. Option added while the quest is taken.
--  * Nightmare in the Tomb (33530) "don't get credit": 'Ritual investigated' (75112) comes from 154933, which the
--    reference casts from Tagar Spinebreaker's (76745) line-of-sight event (list 7674500). Tagar had no such event;
--    added for players on the quest (credit 75112 as well, in case the scene aura does not apply).
--  * Into the Heart of Madness (34157) "npc not found": the ender Soulbinder Nyami 77582 was only spawned in Shadowmoon
--    (Karabor, reference phase 2550); the reference's Talador spawn (LegionCore 331438) is added.
--  * Cut 'Em Out! (36516) "don't collect q items": the Wooly Clefthoofs are unattackable by design (IMMUNE_TO_PC,
--    stunned, feign death - same in the reference) and the hides come from Gaoda's knife (116246 -> 171204 'Remove Hide',
--    nearby-entry target). Nothing handled the knife, and both items were only in the clefthoofs' loot. The knife now
--    targets a clefthoof, which gives a Pristine Clefthoof Hide and leaves (respawns). Sootweed Pitch comes from
--    sootweed in the ogres' camp in retail (reference GO 235888, no spawns anywhere); it drops from the Sootstained ogres
--    in that camp instead (quest item, 60%, 1-2).
--  * Tricks of the Trade (37062) "npc not found": the sleeping trader Ribchewer 86776 was only spawned in the level 3
--    Frostwall map (1153); the Trading Post already exists at level 2 (1330), so he is added there at the same spot.
--
-- Rollback: 2026_09_30_11_world_reported_quests_batch3_rollback.sql

-- Gar'mak Bladetwist
DELETE FROM `creature` WHERE `guid`=90040467;
UPDATE `creature_template` SET `KillCredit1`=82918 WHERE `entry`=82458 AND `KillCredit1`=0;

-- Burn Them Down
UPDATE `creature_template` SET `rank`=0, `minlevel`=1, `maxlevel`=1 WHERE `entry`=77702;

-- The Eldest
DELETE FROM `gossip_menu_option` WHERE `menu_id`=15742 AND `id`=0;
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES (15742,0,0,'Hatock will not keep the Eldest in chains. Let us end this.',0,0,0,0,0,0,'');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=15742 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,15742,0,0,0,9,0,32795,0,0,0,0,'','Ga''nar - confront option - while the quest is taken'),
(15,15742,0,0,0,28,0,32795,0,0,1,0,'','Ga''nar - confront option - until the quest is complete');
-- his old option handler walked a path that does not exist (id 0) and cleared his npc flags (id 21), leaving him
-- unusable for everyone else until Grulloc died
DELETE FROM `smart_scripts` WHERE `entryorguid`=70941 AND `source_type`=0 AND `id` IN (0,21,23,24);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(70941,0,23,24,62,0,100,0,15742,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Ga''nar - On gossip 15742/0 - Close gossip'),
(70941,0,24,0,61,0,100,0,0,0,0,0,45,1,1,0,0,0,0,19,70863,150,0,0,0,0,0,'Ga''nar - Link - Set data 1 on Grulloc (breaks his chains)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=70863 AND `source_type`=0 AND `id`=7;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(70863,0,7,0,38,0,100,0,1,1,0,0,19,33024,0,0,0,0,0,1,0,0,0,0,0,0,0,'Grulloc - On data 1 1 (Ga''nar) - Remove IMMUNE_TO_PC (attackable)');

-- Ambassador to the Ancient
DELETE FROM `smart_scripts` WHERE `entryorguid`=82302 AND `source_type`=0 AND `id`=4;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(82302,0,4,0,64,0,100,0,0,0,0,0,33,81723,0,0,0,0,0,7,0,0,0,0,0,0,0,'Birchus - On gossip hello - Credit ''Talk to Birchus'' (33685)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=5 AND `SourceEntry`=82302 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,5,82302,0,0,9,0,33685,0,0,0,0,'','Birchus - talk credit - while the quest is taken'),
(22,5,82302,0,0,28,0,33685,0,0,1,0,'','Birchus - talk credit - until the quest is complete');
DELETE FROM `creature` WHERE `guid`=610112685 AND `id`=81723;

-- Plant Pruning
DELETE FROM `smart_scripts` WHERE `entryorguid`=81769 AND `source_type`=0 AND `id`=2 AND `action_param1`=154828;

-- Zero Xuks Given
DELETE FROM `gossip_menu_option` WHERE `menu_id`=16886 AND `id`=0;
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES (16886,0,0,'I am ready to watch you commune with Gro the Uncreator.',0,0,0,0,0,0,'');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16886 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16886,0,0,0,9,0,35247,0,0,0,0,'','Bony Xuk - commune option - while the quest is taken'),
(15,16886,0,0,0,28,0,35247,0,0,1,0,'','Bony Xuk - commune option - until the quest is complete');
DELETE FROM `smart_scripts` WHERE `entryorguid`=84748 AND `source_type`=0 AND `id`=1;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(84748,0,1,0,62,0,100,0,16886,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Bony Xuk - On gossip 16886/0 - Close gossip');

-- Nightmare in the Tomb
DELETE FROM `smart_scripts` WHERE `entryorguid`=76745 AND `source_type`=0 AND `id` IN (2,3);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(76745,0,2,3,10,0,100,0,0,40,60000,60000,85,154933,0,0,0,0,0,7,0,0,0,0,0,0,0,'Tagar Spinebreaker - On player in sight (quest) - Invoker cast Play Scene (ritual)'),
(76745,0,3,0,61,0,100,0,0,0,0,0,33,75112,0,0,0,0,0,7,0,0,0,0,0,0,0,'Tagar Spinebreaker - Link - Credit ''Ritual investigated''');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=3 AND `SourceEntry`=76745 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,3,76745,0,0,9,0,33530,0,0,0,0,'','Tagar - ritual scene - while the quest is taken'),
(22,3,76745,0,0,28,0,33530,0,0,1,0,'','Tagar - ritual scene - until the quest is complete');

-- Into the Heart of Madness / Tricks of the Trade
DELETE FROM `creature` WHERE `guid` IN (90040474,90040475);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040474,77582,1116,6662,7000,1,65535,0,0,0,0,1503.44,3972.18,227.38,0.752261,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040475,86776,1330,7004,7210,1,65535,0,0,0,0,5742.32,4572.09,139.755,4.18968,300,0,0,0,0,0,0,0,0,0,0,0,0,0);

-- Cut 'Em Out!
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=171204;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES (13,1,171204,0,0,31,0,3,72162,0,0,0,'','Remove Hide - Wooly Clefthoof');
DELETE FROM `smart_scripts` WHERE `entryorguid`=72162 AND `source_type`=0 AND `id` IN (1,2);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(72162,0,1,2,8,0,100,0,171204,0,0,0,56,116195,1,0,0,0,0,7,0,0,0,0,0,0,0,'Wooly Clefthoof - On Remove Hide - Give Pristine Clefthoof Hide'),
(72162,0,2,0,61,0,100,0,0,0,0,0,41,1000,0,0,0,0,0,1,0,0,0,0,0,0,0,'Wooly Clefthoof - Link - Despawn (respawns)');
DELETE FROM `creature_loot_template` WHERE `entry`=72162 AND `item` IN (116195,116351);
DELETE FROM `creature_loot_template` WHERE `entry` IN (72833,72752,73490,73698) AND `item`=116351;
INSERT INTO `creature_loot_template` (`entry`,`item`,`ChanceOrQuestChance`,`lootmode`,`groupid`,`mincountOrRef`,`maxcount`,`itemBonuses`) VALUES
(72833,116351,-60,1,0,1,2,''),(72752,116351,-60,1,0,1,2,''),(73490,116351,-60,1,0,1,2,''),(73698,116351,-60,1,0,1,2,'');
