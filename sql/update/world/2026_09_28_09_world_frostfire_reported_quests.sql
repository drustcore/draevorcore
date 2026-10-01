-- Frostfire Ridge - player reports.
--
-- Honor Has Its Rewards (33816): the objective "Receive Blessing from Shamanstone" (76411) is credited by
-- spells 155347 "Spirit of the Wolf" / 154253 "Blessing of the Wolf" (SpellEffect 90 misc 76411 on the
-- caster), picked from gossip menu 16246 on a Frostwolf Shamanstone. The quest's stone is 226468 at Wor'gol
-- (the objective POI point 5963,6437 is its spawn 4909211), which opens that menu but had no AI, so the
-- choice did nothing. Stone 230544 shares the same menu and already has the SmartGameObjectAI rows
-- (gossip select -> invoker casts the chosen buff -> close gossip); they are copied to 226468.
-- POI blob 3 (the stone) belongs to objective index 1, the quest's only objective.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=226468;
DELETE FROM `smart_scripts` WHERE `entryorguid`=226468 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(226468,1,0,8,62,0,100,0,16246,0,0,0,85,155347,0,0,0,0,0,7,0,0,0,0,0,0,0,'Spirit of the Wolf - 0'),
(226468,1,2,9,62,0,100,0,16246,1,0,0,85,154253,0,0,0,0,0,7,0,0,0,0,0,0,0,'Blessing of the Wolf - 1'),
(226468,1,3,10,62,0,100,0,16246,2,0,0,85,155344,0,0,0,0,0,7,0,0,0,0,0,0,0,'Buffeting Galefury - 2'),
(226468,1,4,11,62,0,100,0,16246,3,0,0,85,155346,0,0,0,0,0,7,0,0,0,0,0,0,0,'Ogrish Fortitude - 3'),
(226468,1,5,12,62,0,100,0,16246,4,0,0,85,155315,0,0,0,0,0,7,0,0,0,0,0,0,0,'Touched by Fire - 4'),
(226468,1,6,13,62,0,100,0,16246,5,0,0,85,155334,0,0,0,0,0,7,0,0,0,0,0,0,0,'Touched by Ice - 5'),
(226468,1,8,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Spirit of the Wolf - On gossip option select - Close gossip'),
(226468,1,9,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Blessing of the Wolf - On gossip option select - Close gossip'),
(226468,1,10,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Buffeting Galefury - On gossip option select - Close gossip'),
(226468,1,11,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Ogrish Fortitude - On gossip option select - Close gossip'),
(226468,1,12,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Touched by Fire - On gossip option select - Close gossip'),
(226468,1,13,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Touched by Ice - On gossip option select - Close gossip');
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33816 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;

-- Save Wolf Home (33468): every objective blob was on ObjectiveIndex 0. uwow links them by
-- QuestObjectiveID (Idx1 = live BlobIndex): 2 -> Korhol (1), 3 -> Trokar (2), 4 -> Zhakta (3),
-- 5 -> Thunderlord Invaders (4); blob 1 is "Go to Wor'gol" (0).
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33468 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=33468 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=33468 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=4 WHERE `QuestID`=33468 AND `BlobIndex`=5 AND `ObjectiveIndex`=0;

-- At the End of Your Rope (34070): the Sky Rider area blob belongs to objective index 1 (the quest's only
-- objective). Only the POI is fixed here - the harpoon mechanic itself is still open, see the report.
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34070 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;

-- Tricks of the Trade (37062): using the item casts 174569 "Rouse Trader" on the sleeping trader 86776,
-- whose SmartAI (spell hit -> credit 87254, talk, stand up) exists but never ran - AIName was empty.
-- uwow has AIName SmartAI on 86776.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=86776;
