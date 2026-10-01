-- Shadowmoon Valley - player reports.
--
-- Every one of these quests died the same way: the credit was never handed out. The
-- reference server keeps the whole ritual chain in SmartAI "action lists"
-- (source_type 9). This database has the creatures that call those lists, but not one
-- of the lists themselves, so the gossip option and the events behind it resolve to
-- nothing and the objectives sit at 0/1 forever.
--
-- The Missing Piece Behind All Of Them
--   Exarch Maladaar (88972) has four rows calling 8897200-8897203, and every one of
--   them was empty. 8897200 hands out 82547 and 8897203 hands out 82548 - the two
--   objectives of Speaker for the Dead (34789), so the quest stopped dead at the
--   "I am ready. Begin the ritual" line. The ritual's two summoned NPCs (82543 Shrakun,
--   82545 Spirit of Hataaru) were never created either: they are summoned from the very
--   same lists. 80073 called 8007300 for the same reason.
--
-- Speaker For The Dead (34789)
--   Objectives 82547 "Begin the Ritual" and 82548 "Defend Hataaru's Spirit". The four
--   Maladaar action lists are restored as they are in the reference: the ritual summons
--   Shrakun and the Hataaru spirit, binds them (166253 Spiritbinding) and gives both
--   credits, then clears the dynamic flags again.
--
-- Trust No One (35552)
--   Objective 82925 "Discover the Infiltrator's Hideout". The reference credits it
--   from creature 231017, which does not exist here at all - no template, no script.
--   Added the template (invisible; it hands the credit out on sight) and its one
--   SmartAI row. It stays out of `creature` on purpose - retail never spawns it.
--
-- Slumberbloom (34997)
--   Objective 80720 "Destroy Slumberblooms" x8. The only thing that gives it is
--   Slumberbloom (80642) being hit by 163085 "Stone Throw"; no spell has a
--   KILL_CREDIT effect for 80720. The live 80642 had aggro/evade/home rows only, so
--   the plants soaked the throws and nothing counted. Added the spellhit row and the
--   despawn link that follows it, as in the reference.
--
-- Forbidden Love (34847)
--   Objectives 80250 Dol'mak, 80252 "Find Kral'za" and 76295 Dark Apparition. Neither
--   80252 nor 76295 is a real spawn: Kral'za (80251) hands out 80252 on update once
--   the fight is over, and Dol'mak summons 76295 when he dies, its death then setting
--   DATA 1 on Kral'za so he walks off. All three rows were missing. The zero spawn
--   count for 80252/76295 is correct and was left alone.
--
-- Checked against the same reference and already correct here, so not touched:
--   Cooking With Unstable Herbs (33788) - 80862 spellclick 163107, Fiona 76204, gossip
--     16242 and the 76265 scripts are in place.
--   Friend Of The Exarchs (34788) and The Critical Path (34676/37183) - starters,
--     enders, POIs and Dungar's taxi rows (81103) are all present.

-- --------------------------------------------------------------------------
-- Speaker For The Dead (34789) + Exarch Maladaar (80073): restore the action
-- lists that 88972 and 80073 already point at.
-- --------------------------------------------------------------------------
DELETE FROM `smart_scripts` WHERE `entryorguid`=8007300 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897200 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897201 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897202 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897203 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(8007300,9,0,0,0,0,100,0,0,0,0,0,1,4,0,0,0,0,0,19,80078,100,0,0,0,0,0,'Экзарх Акама - Say Line Event'),
(8007300,9,1,0,0,0,100,0,4000,4000,4000,4000,1,0,0,0,0,0,0,19,80076,100,0,0,0,0,0,'Экзарх Отаар - Say Line Event'),
(8007300,9,2,0,0,0,100,0,6000,6000,6000,6000,1,0,0,0,0,0,0,19,80079,100,0,0,0,0,0,'Экзарх Найель - Say Line Event'),
(8007300,9,3,0,0,0,100,0,5000,5000,5000,5000,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8007300,9,4,0,0,0,100,0,5000,5000,5000,5000,1,12,0,0,0,0,0,19,80076,100,0,0,0,0,0,'Экзарх Отаар - Say Line Event'),
(8007300,9,5,0,0,0,100,0,5000,5000,5000,5000,1,2,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8007300,9,6,0,0,0,100,0,5000,5000,5000,5000,1,5,0,0,0,0,0,19,80078,100,0,0,0,0,0,'Экзарх Акама - Say Line Event'),
(8007300,9,7,0,0,0,100,0,3000,3000,3000,3000,1,13,0,0,0,0,0,19,80076,100,0,0,0,0,0,'Экзарх Отаар - Say Line Event'),
(8897200,9,0,0,0,0,100,0,0,0,0,0,1,10,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897200,9,1,0,0,0,100,0,0,0,0,0,94,256,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Set Dynamic Flags'),
(8897200,9,2,0,0,0,100,0,0,0,0,0,33,82547,0,0,0,0,0,16,0,0,0,0,0,0,0,'Экзарх Маладаар - Kill Credit'),
(8897200,9,3,0,0,0,100,0,6000,6000,0,0,1,6,0,0,0,0,0,19,77582,100,0,0,0,0,0,'Стражница душ Ниами - Say Line Event'),
(8897200,9,4,0,0,0,100,0,2000,2000,0,0,11,166253,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Cast Spell'),
(8897200,9,5,0,0,0,100,0,1000,1000,0,0,1,11,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897200,9,6,0,0,0,100,0,1000,1000,0,0,86,166253,0,19,77582,100,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Cross Cast Spell'),
(8897200,9,7,0,0,0,100,0,8000,8000,0,0,12,82543,1,120000,0,0,0,8,0,0,0,1491.89,-2206.59,89.172,1.41017,'Экзарх Маладаар - Summon'),
(8897201,9,0,0,0,0,100,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897201,9,1,0,0,0,100,0,6000,6000,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897202,9,0,0,0,0,100,0,0,0,0,0,1,0,0,0,0,0,0,19,77582,100,0,0,0,0,0,'Стражница душ Ниами - Say Line Event'),
(8897202,9,1,0,0,0,100,0,0,0,0,0,12,82545,1,120000,0,0,0,8,0,0,0,1492.01,-2206.51,88.9182,3.32143,'Экзарх Маладаар - Summon'),
(8897202,9,2,0,0,0,100,0,5000,5000,0,0,1,2,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897202,9,3,0,0,0,100,0,6000,6000,0,0,1,3,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897203,9,0,0,0,0,100,0,0,0,0,0,33,82548,0,0,0,0,0,16,0,0,0,0,0,0,0,'Экзарх Маладаар - Kill Credit'),
(8897203,9,1,0,0,0,100,0,2000,2000,0,0,1,6,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897203,9,2,0,0,0,100,0,4000,4000,0,0,1,2,0,0,0,0,0,19,77582,100,0,0,0,0,0,'Стражница душ Ниами - Say Line Event'),
(8897203,9,3,0,0,0,100,0,7000,7000,0,0,1,7,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897203,9,4,0,0,0,100,0,8000,8000,0,0,1,13,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Say Line Event'),
(8897203,9,5,0,0,0,100,0,0,0,0,0,94,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Экзарх Маладаар - Remove Dynamic Flags');

-- --------------------------------------------------------------------------
-- Trust No One (35552): the Infiltrator Spy that hands out 82925.
-- It is a template only - the credit is given on sight, never on a kill.
-- --------------------------------------------------------------------------
DELETE FROM `creature_template` WHERE `entry`=231017;
INSERT INTO `creature_template` (`entry`,`name`,`subname`,`minlevel`,`maxlevel`,`faction`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`AIName`,`scriptname`,`modelid1`,`modelid2`,`modelid3`,`modelid4`) VALUES
(231017,'Infiltrator Spy','',100,100,35,0,128,0,0,'SmartAI','',0,0,0,0);

-- --------------------------------------------------------------------------
-- Slumberbloom (34997) and Forbidden Love (34847).
-- These creatures already have live rows (80642 keeps its aggro/evade/home
-- script, 80250/80251 their combat and waypoint rows), so only the new rows
-- are deleted and re-inserted - nothing else on these creatures is touched.
-- The ids are shifted past the live ones and the 80642 link follows.
-- --------------------------------------------------------------------------
DELETE FROM `smart_scripts` WHERE `entryorguid`=76295 AND `source_type`=0 AND `id`=1;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80250 AND `source_type`=0 AND `id`=3;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80251 AND `source_type`=0 AND `id`=4;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80642 AND `source_type`=0 AND `id`=7;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80642 AND `source_type`=0 AND `id`=8;
DELETE FROM `smart_scripts` WHERE `entryorguid`=231017 AND `source_type`=0 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(76295,0,1,0,6,0,100,0,0,0,0,0,45,0,1,0,0,0,0,11,80251,20,0,0,0,0,0,'on death - set data'),
(80250,0,3,2,6,0,100,0,0,0,0,0,12,76295,6,60000,0,0,0,1,0,0,0,0,0,0,0,'on death - cast sum creature'),
(80251,0,4,0,60,0,100,0,1000,1000,1000,1000,33,80252,0,0,0,0,0,18,10,0,0,0,0,0,0,'on update - give credit'),
(80642,0,7,8,8,0,100,0,163085,0,0,0,33,80720,0,0,0,0,0,7,0,0,0,0,0,0,0,'on spellhit - give credit'),
(80642,0,8,8,61,0,100,0,0,0,0,0,41,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'link - despawn'),
(231017,0,0,0,10,0,100,0,1,30,0,0,33,82925,0,0,0,0,0,7,0,0,0,0,0,0,0,'Kill Credit');

COMMIT;
