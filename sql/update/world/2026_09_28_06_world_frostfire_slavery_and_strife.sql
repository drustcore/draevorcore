-- Frostfire Ridge - Slavery and Strife (33119): slaves in the POI area were attackable and could not be
-- freed, the quest pointed at the wrong NPCs.
--
-- References (uwow, world, LegionCore_world_2020_04_25.sql) all agree:
--   objective 270873 = type 0 (NPC) Frostwolf Slave 72830 x5, objective 273604 = type 0 Mulverick 72890
--   x1 with flag 0x2 (hidden until the previous one is done). Live had type 3 (talk to) on 72880 and 79047.
--   72830 slaves (13) are freed by clicking the "Ball and Chain" next to them (GO 221674, goober spell
--   146292 "Send General Trigger 1"); the slave's SmartAI reacts to that spell hit with credit, a line,
--   an emote and a despawn. Live had 9 slaves at other positions, faction 7 (attackable neutral),
--   an empty AIName (so the SmartAI rows never ran) and none of the 14 chains.
-- 72880 is an ambient slave elsewhere in the mines (its chains are GO 221686); no reference uses it for
-- any quest, so the gossip credit added for it in 2026_09_28_02 is removed.
--
-- Deviations from the references, each needed by this core:
--  * 72830 faction 35 (as in `world`) instead of 2656: 2656 lists faction 14 as an enemy, so the slaves
--    would attack the Sootstained ogres (faction 14) around them.
--  * Credit row targets the closest player within 10 yd. The reference's PLAYER_DISTANCE 1 yd never
--    reaches the player: a goober spell is cast by a temporary trigger at the chain (GameObject::CastSpell),
--    so the invoker is the trigger and the clicking player stands up to ~5 yd from the chain.
--  * Spell 146292 implicit targets limited to 72830, so a click doesn't also hit the player or the ogres.
--  * POI blob 2 (Mulverick's point) moved to objective index 1; uwow links it via QuestObjectiveID 273604,
--    which the live table doesn't have.

-- 1. Undo the 72880 gossip credit from 2026_09_28_02.
DELETE FROM `smart_scripts` WHERE `entryorguid`=72880 AND `source_type`=0 AND `id`=0 AND `event_type`=62 AND `event_param1`=930100;
UPDATE `creature_template` SET `npcflag`=0, `gossip_menu_id`=0, `AIName`='' WHERE `entry`=72880;
DELETE FROM `gossip_menu_option` WHERE `menu_id`=930100;
DELETE FROM `gossip_menu` WHERE `entry`=930100;
DELETE FROM `npc_text` WHERE `ID`=930100;

-- 2. Objectives back to the reference.
UPDATE `quest_template_objective` SET `Type`=0, `ObjectID`=72830 WHERE `ID`=270873 AND `QuestID`=33119;
UPDATE `quest_template_objective` SET `Type`=0, `ObjectID`=72890, `Flags`=2 WHERE `ID`=273604 AND `QuestID`=33119;

-- 3. Frostwolf Slave 72830: friendly, SmartAI on, credit reaches the player who clicked the chain.
UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=72830;
UPDATE `smart_scripts` SET `target_type`=21, `target_param1`=10 WHERE `entryorguid`=72830 AND `source_type`=0 AND `id`=0 AND `action_type`=33;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=146292;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,146292,0,0,31,0,3,72830,0,0,0,'','Send General Trigger 1 (Ball and Chain) - only hits Frostwolf Slave 72830');

-- 4. Slave and chain spawns from the reference (uwow = LegionCore dump positions).
DELETE FROM `creature` WHERE `id`=72830;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040200,72830,1116,6720,6850,1,65535,0,0,0,0,6694.29,5964.08,126.797,3.75634,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040201,72830,1116,6720,6850,1,65535,0,0,0,0,6627.67,5876.16,134.707,0.184802,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040202,72830,1116,6720,6850,1,65535,0,0,0,0,6535.95,5816.93,154.28,2.15492,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040203,72830,1116,6720,6850,1,65535,0,0,0,0,6527.62,5745.03,153.803,4.4847,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040204,72830,1116,6720,6849,1,65535,0,0,0,0,6660.69,5771.21,156.374,2.04119,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040205,72830,1116,6720,6850,1,65535,0,0,0,0,6652.3,5928.69,126.797,1.13782,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040206,72830,1116,6720,6850,1,65535,0,0,0,0,6589.55,5854.39,142.408,1.43359,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040207,72830,1116,6720,6850,1,65535,0,0,0,0,6583.11,5880.27,141.951,3.85456,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040208,72830,1116,6720,6850,1,65535,0,0,0,0,6692.9,5978.6,127.577,1.40696,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040209,72830,1116,6720,6850,1,65535,0,0,0,0,6588.63,5798.71,153.9,3.85456,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040210,72830,1116,6720,6850,1,65535,0,0,0,0,6587.77,5759.06,166.612,3.11843,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040211,72830,1116,6720,6850,1,65535,0,0,0,0,6517.84,5781.12,154.126,3.9995,300,0,0,35006,0,0,0,0,0,0,0,0,0,0),
(90040212,72830,1116,6720,6850,1,65535,0,0,0,0,6575.51,5737.43,167.062,3.85456,300,0,0,35006,0,0,0,0,0,0,0,0,0,0);

DELETE FROM `gameobject` WHERE `id`=221674;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`isActive`,`custom_flags`) VALUES
(90040200,221674,1116,6720,6850,1,65535,0,0,6651.57,5929.78,126.714,4.20927,0,0,0,0,120,255,1,0,0),
(90040201,221674,1116,6720,6850,1,65535,0,0,6525.22,5850.34,142.769,3.62871,0,0,0,0,120,255,1,0,0),
(90040202,221674,1116,6720,6850,1,65535,0,0,6616.09,5910.21,131.22,2.62551,0,0,0,0,120,255,1,0,0),
(90040203,221674,1116,6720,6850,1,65535,0,0,6596.98,5924.27,126.714,5.63064,0,0,0,0,120,255,1,0,0),
(90040204,221674,1116,6720,6850,1,65535,0,0,6588.54,5855.22,142.358,4.50503,0,0,0,0,120,255,1,0,0),
(90040205,221674,1116,6720,6850,1,65535,0,0,6584.14,5880.09,141.866,2.28244,0,0,0,0,120,255,1,0,0),
(90040206,221674,1116,6720,6850,1,65535,0,0,6693.06,5979.06,126.714,2.34728,0,0,0,0,120,255,1,0,0),
(90040207,221674,1116,6720,6850,1,65535,0,0,6601.4,5818.92,154.109,2.51231,0,0,0,0,120,255,1,0,0),
(90040208,221674,1116,6720,6850,1,65535,0,0,6586.82,5799,153.802,4.77767,0,0,0,0,120,255,1,0,0),
(90040209,221674,1116,6720,6850,1,65535,0,0,6528.84,5795.86,153.934,2.57136,0,0,0,0,120,255,1,0,0),
(90040210,221674,1116,6720,6850,1,65535,0,0,6517.87,5782.11,154.058,4.05069,0,0,0,0,120,255,1,0,0),
(90040211,221674,1116,6720,6850,1,65535,0,0,6576.54,5737.24,167.092,2.28244,0,0,0,0,120,255,1,0,0),
(90040212,221674,1116,6720,6850,1,65535,0,0,6587.7,5757.85,166.527,0.825898,0,0,0,0,120,255,1,0,0),
(90040213,221674,1116,6720,6850,1,65535,0,0,6522.25,5758.28,153.72,4.23576,0,0,0,0,120,255,1,0,0);

-- 5. POI: Mulverick's point belongs to "Find Mulverick" (objective index 1).
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33119 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
