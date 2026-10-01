-- Friendly line-of-sight triggers that NPCs could fire (39 events on 36 spawned creatures).
-- These SmartAI events fire when a non-hostile unit comes within range (OOC_LOS, param1 1) and then act on that unit:
-- kill credit, item or area credit to it, or make it cast a spell. None checked that the unit is a player, and
-- friendly NPCs count too: Durotan in Old Friends, New Enemies (fixed with a quest condition in 2026_09_30_22) was
-- fired every second by the Grom'kar next to him, so the credit went to them and he kept despawning. 27 of these
-- have other non-hostile NPCs within range of their spawns right now (e.g. Vile Fin Tadpoles firing each other and
-- despawning, Gol'kosh the Axe, Phlox, Jarrod Hamby, Ravenspeaker Sekara, Thaelin Darkanvil in Draenor).
-- Each event now needs the triggering unit to be a player (condition 32 TYPE_MASK, TYPEMASK_PLAYER). Conditions are
-- checked before the event runs, so an NPC no longer uses up a one-shot event or its cooldown.
-- Events that also give credit to other targets (e.g. players in range when an escort arrives) are left alone.
-- Rollback: 2026_09_30_23_world_los_triggers_players_only_rollback.sql

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `ConditionTypeOrReference`=32 AND ((`SourceEntry`=21469 AND `SourceGroup`=1) OR (`SourceEntry`=23813 AND `SourceGroup`=1) OR (`SourceEntry`=23814 AND `SourceGroup`=1) OR (`SourceEntry`=29454 AND `SourceGroup`=1) OR (`SourceEntry`=29455 AND `SourceGroup`=1) OR (`SourceEntry`=29468 AND `SourceGroup`=1) OR (`SourceEntry`=38937 AND `SourceGroup`=11) OR (`SourceEntry`=42704 AND `SourceGroup`=11) OR (`SourceEntry`=48650 AND `SourceGroup`=11) OR (`SourceEntry`=59113 AND `SourceGroup`=1) OR (`SourceEntry`=73877 AND `SourceGroup`=1) OR (`SourceEntry`=74667 AND `SourceGroup`=1) OR (`SourceEntry`=75167 AND `SourceGroup`=1) OR (`SourceEntry`=75167 AND `SourceGroup`=2) OR (`SourceEntry`=75218 AND `SourceGroup`=1) OR (`SourceEntry`=75874 AND `SourceGroup`=1) OR (`SourceEntry`=75924 AND `SourceGroup`=1) OR (`SourceEntry`=80166 AND `SourceGroup`=1) OR (`SourceEntry`=80166 AND `SourceGroup`=3) OR (`SourceEntry`=80740 AND `SourceGroup`=1) OR (`SourceEntry`=85567 AND `SourceGroup`=1) OR (`SourceEntry`=85567 AND `SourceGroup`=3) OR (`SourceEntry`=85732 AND `SourceGroup`=1) OR (`SourceEntry`=91291 AND `SourceGroup`=1) OR (`SourceEntry`=91324 AND `SourceGroup`=2) OR (`SourceEntry`=91386 AND `SourceGroup`=1) OR (`SourceEntry`=92619 AND `SourceGroup`=1) OR (`SourceEntry`=92804 AND `SourceGroup`=1) OR (`SourceEntry`=95760 AND `SourceGroup`=1) OR (`SourceEntry`=95799 AND `SourceGroup`=2) OR (`SourceEntry`=96255 AND `SourceGroup`=1) OR (`SourceEntry`=99173 AND `SourceGroup`=1) OR (`SourceEntry`=104573 AND `SourceGroup`=1) OR (`SourceEntry`=104645 AND `SourceGroup`=1) OR (`SourceEntry`=107622 AND `SourceGroup`=1) OR (`SourceEntry`=111403 AND `SourceGroup`=1) OR (`SourceEntry`=113937 AND `SourceGroup`=1) OR (`SourceEntry`=231005 AND `SourceGroup`=2) OR (`SourceEntry`=231017 AND `SourceGroup`=1));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,21469,0,0,32,0,16,0,0,0,0,'','Daranelle - friendly LOS trigger: players only'),
(22,1,23813,0,0,32,0,16,0,0,0,0,'','Zul''Aman - Dragonhawk God Invisman - friendly LOS trigger: players only'),
(22,1,23814,0,0,32,0,16,0,0,0,0,'','Zul''Aman - Eagle God Invisman - friendly LOS trigger: players only'),
(22,1,29454,0,0,32,0,16,0,0,0,0,'','Burr - friendly LOS trigger: players only'),
(22,1,29455,0,0,32,0,16,0,0,0,0,'','Gerk - friendly LOS trigger: players only'),
(22,1,29468,0,0,32,0,16,0,0,0,0,'','Crusader Dargath - friendly LOS trigger: players only'),
(22,11,38937,0,0,32,0,16,0,0,0,0,'','Vile Fin Tadpole - friendly LOS trigger: players only'),
(22,11,42704,0,0,32,0,16,0,0,0,0,'','Jintha''Alor Tiki Mask Fire Bunny - friendly LOS trigger: players only'),
(22,11,48650,0,0,32,0,16,0,0,0,0,'','Whrilpool Controller Bunny (CSA) - friendly LOS trigger: players only'),
(22,1,59113,0,0,32,0,16,0,0,0,0,'','Generic Bunny - friendly LOS trigger: players only'),
(22,1,73877,0,0,32,0,16,0,0,0,0,'','Jarrod Hamby - friendly LOS trigger: players only'),
(22,1,74667,0,0,32,0,16,0,0,0,0,'','Phlox - friendly LOS trigger: players only'),
(22,1,75167,0,0,32,0,16,0,0,0,0,'','Gol''kosh the Axe - friendly LOS trigger: players only'),
(22,2,75167,0,0,32,0,16,0,0,0,0,'','Gol''kosh the Axe - friendly LOS trigger: players only'),
(22,1,75218,0,0,32,0,16,0,0,0,0,'','Kill Credit: Laughing Skull Nuke - friendly LOS trigger: players only'),
(22,1,75874,0,0,32,0,16,0,0,0,0,'','Thaelin Darkanvil - friendly LOS trigger: players only'),
(22,1,75924,0,0,32,0,16,0,0,0,0,'','Gazlowe - friendly LOS trigger: players only'),
(22,1,80166,0,0,32,0,16,0,0,0,0,'','Kill Credit: Portal Taken - friendly LOS trigger: players only'),
(22,3,80166,0,0,32,0,16,0,0,0,0,'','Kill Credit: Portal Taken - friendly LOS trigger: players only'),
(22,1,80740,0,0,32,0,16,0,0,0,0,'','Ravenspeaker Sekara - friendly LOS trigger: players only'),
(22,1,85567,0,0,32,0,16,0,0,0,0,'','Goren Egg - friendly LOS trigger: players only'),
(22,3,85567,0,0,32,0,16,0,0,0,0,'','Goren Egg - friendly LOS trigger: players only'),
(22,1,85732,0,0,32,0,16,0,0,0,0,'','Toxic Slimemold - friendly LOS trigger: players only'),
(22,1,91291,0,0,32,0,16,0,0,0,0,'','Reshad - friendly LOS trigger: players only'),
(22,2,91324,0,0,32,0,16,0,0,0,0,'','Braknoth - friendly LOS trigger: players only'),
(22,1,91386,0,0,32,0,16,0,0,0,0,'','Guarm - friendly LOS trigger: players only'),
(22,1,92619,0,0,32,0,16,0,0,0,0,'','Mayor Heathrow - friendly LOS trigger: players only'),
(22,1,92804,0,0,32,0,16,0,0,0,0,'','Kill Credit: The Fall - friendly LOS trigger: players only'),
(22,1,95760,0,0,32,0,16,0,0,0,0,'','Liftbrul - friendly LOS trigger: players only'),
(22,2,95799,0,0,32,0,16,0,0,0,0,'','Damrul the Stronk - friendly LOS trigger: players only'),
(22,1,96255,0,0,32,0,16,0,0,0,0,'','Credit - Vrykul Champion Missing - friendly LOS trigger: players only'),
(22,1,99173,0,0,32,0,16,0,0,0,0,'','Slimeweed - friendly LOS trigger: players only'),
(22,1,104573,0,0,32,0,16,0,0,0,0,'','Lyessa Bloomwatcher - friendly LOS trigger: players only'),
(22,1,104645,0,0,32,0,16,0,0,0,0,'','Controller Bunny - friendly LOS trigger: players only'),
(22,1,107622,0,0,32,0,16,0,0,0,0,'','Glutonia - friendly LOS trigger: players only'),
(22,1,111403,0,0,32,0,16,0,0,0,0,'','Blob Bunny - friendly LOS trigger: players only'),
(22,1,113937,0,0,32,0,16,0,0,0,0,'','Invisible Stalker - friendly LOS trigger: players only'),
(22,2,231005,0,0,32,0,16,0,0,0,0,'','Kill Credit - friendly LOS trigger: players only'),
(22,1,231017,0,0,32,0,16,0,0,0,0,'','Infiltrator Spy - friendly LOS trigger: players only');
