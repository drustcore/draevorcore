-- Diamonds Are Forever (36380) - fallback for the credit added in 2026_09_28_05.
-- The quest start script only runs when the quest is taken from a quest giver (Player::AddQuest with a
-- questGiver), so it never fires for characters that already had the quest before that fix, for `.quest add`,
-- or when the character logs out during the 8 s "crafting". Those stayed at 0/1 (seen in game 2026-09-28).
-- Orolak (85106, already SmartAI) now also gives credit 85322 to a character that moves within 10 yd of him
-- while 36380 is in its log (conditions: event id 1 -> SourceGroup 2, invoker has the quest).
DELETE FROM `smart_scripts` WHERE `entryorguid`=85106 AND `source_type`=0 AND `id`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(85106,0,1,0,10,0,100,0,1,10,5000,5000,33,85322,0,0,0,0,0,7,0,0,0,0,0,0,0,'Gem Grinder Orolak - OOC LOS with Diamonds Are Forever taken - Quest credit 85322');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=2 AND `SourceEntry`=85106 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,2,85106,0,0,9,0,36380,0,0,0,0,'','Gem Grinder Orolak - fallback credit only with Diamonds Are Forever taken');
