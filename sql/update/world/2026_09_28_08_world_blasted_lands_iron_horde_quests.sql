-- Blasted Lands (map 1190) - player reports on two Iron Horde invasion quests.
--
-- Investigating the Invasion (36292): the ender, Thrall 84928, had no spawn, so the quest could not be
-- turned in (Under Siege 35746 is also offered by him). Spawned at the uwow position (map 0 there, same
-- coordinates as this DB's map 1190 copy of the zone - Thrall 82851 and Okrilla 76609 sit at the uwow
-- coordinates too); phaseMask 1 like Okrilla and the other map 1190 spawns next to it.
--
-- Under Siege (35746): objective 274033 pointed at 82273, a hostile Iron Demolisher with no spawns.
-- uwow and world both use 82298, the clickable Demolisher: spellclick 165603 "Sabotaging" (2 s cast,
-- SpellEffect 134 KILL_CREDIT2 misc 82298 on the caster), then its SmartAI kills it after 3 s. Live had
-- the spellclick row and the event-73 SmartAI row, but no UNIT_NPC_FLAG_SPELLCLICK (client can't click),
-- an empty AIName and no actionlist 8229800. Clicking is limited to characters on the quest (same pattern
-- as 2026_09_28_01), otherwise passers-by destroy the three Demolishers for 5 minutes.

DELETE FROM `creature` WHERE `guid`=90040300 AND `id`=84928;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040300,84928,1190,4,2517,1,1,0,0,0,0,-11355.7,-2980.1,0.532817,3.24563,300,0,0,0,0,0,0,0,0,0,0,0,0,0);

UPDATE `quest_template_objective` SET `ObjectID`=82298 WHERE `ID`=274033 AND `QuestID`=35746 AND `ObjectID`=82273;

UPDATE `creature_template` SET `npcflag`=`npcflag`|0x01000000, `AIName`='SmartAI' WHERE `entry`=82298;

DELETE FROM `smart_scripts` WHERE `entryorguid`=8229800 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(8229800,9,0,0,0,0,100,0,3000,3000,0,0,37,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Iron Demolisher - Actionlist - Die 3 s after being sabotaged');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=82298;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,82298,165603,0,0,9,0,35746,0,0,0,0,'','Iron Demolisher - spell click only with Under Siege taken');
