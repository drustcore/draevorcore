-- Gorgrond - player reports.
--
-- Basic Skulltaking (35016): "Dead Skulltaker" 80807 had no spawns (19 in uwow, noted as a later stage in
-- 2026_09_11_20). Even with spawns the skull could not be taken: the spell click casts 163251
-- "Skull Taking", a PICKPOCKET effect, and Spell::EffectPickPocket returns early on friendly targets
-- (80807 is faction 35 in every reference). The corpse also had no UNIT_NPC_FLAG_SPELLCLICK and an empty
-- AIName, so its existing "despawn 5 s after click" row never ran.
-- The skull is now handed over by the corpse's SmartAI on click (SMART_ACTION_ADD_ITEM), clicking is
-- limited to characters on the quest, and the 19 uwow spawns are added (phaseMask 1 like the 68 live
-- creatures around them; spawntimesecs 1 as in uwow - the corpse comes back right after its despawn).
UPDATE `creature_template` SET `npcflag`=`npcflag`|0x01000000, `AIName`='SmartAI' WHERE `entry`=80807;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80807 AND `source_type`=0 AND `id`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(80807,0,1,0,73,0,100,0,0,0,0,0,56,112640,1,0,0,0,0,7,0,0,0,0,0,0,0,'Dead Skulltaker - On spell click - Give Skulltaker Skull to clicker');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=80807;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,80807,163251,0,0,9,0,35016,0,0,0,0,'','Dead Skulltaker - spell click only with Basic Skulltaking taken');

DELETE FROM `creature` WHERE `guid` BETWEEN 90040301 AND 90040319 AND `id`=80807;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040301,80807,1116,6721,7149,1,1,0,0,0,0,6018.18,604.884,23.6465,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040302,80807,1116,6721,7149,1,1,0,0,0,0,6080.73,572.63,25.3311,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040303,80807,1116,6721,7149,1,1,0,0,0,0,6038.06,547.198,19.7864,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040304,80807,1116,6721,7149,1,1,0,0,0,0,6067.38,523.991,15.2225,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040305,80807,1116,6721,7149,1,1,0,0,0,0,6064.23,497.809,13.4125,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040306,80807,1116,6721,7149,1,1,0,0,0,0,6069.24,475.17,10.772,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040307,80807,1116,6721,7149,1,1,0,0,0,0,6094.86,603.646,26.6699,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040308,80807,1116,6721,7149,1,1,0,0,0,0,6162.48,510.036,19.9605,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040309,80807,1116,6721,7149,1,1,0,0,0,0,6186.43,495.658,23.0791,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040310,80807,1116,6721,7149,1,1,0,0,0,0,6127.22,569.59,26.4905,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040311,80807,1116,6721,7149,1,1,0,0,0,0,6216.85,507.017,27.3719,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040312,80807,1116,6721,7149,1,1,0,0,0,0,6155.66,454.99,5.13444,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040313,80807,1116,6721,7149,1,1,0,0,0,0,6165.19,456.78,7.30413,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040314,80807,1116,6721,7149,1,1,0,0,0,0,6099.13,447.899,-0.602211,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040315,80807,1116,6721,7149,1,1,0,0,0,0,6190.42,454.116,6.47542,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040316,80807,1116,6721,7149,1,1,0,0,0,0,6128.62,506.5,9.57173,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040317,80807,1116,6721,7149,1,1,0,0,0,0,6117.24,469.943,5.01287,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040318,80807,1116,6721,7149,1,1,0,0,0,0,6256.42,453.776,9.99784,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040319,80807,1116,6721,7149,1,1,0,0,0,0,6247.86,497.849,22.4124,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0);

-- The Axe of Kor'gall (34703): Kor'gall 77020 stood three times on the same spot - the reference spawn
-- (1441349, phaseMask 1) plus two phaseMask 2 copies (610112415/416), so a character seeing both phases
-- pulled three bosses at once. Keep the reference spawn, make it visible in every phase like the other
-- spawns around it (Bruto, Kash'drakor, Nazgrel's Cage: 65535) and drop the copies.
UPDATE `creature` SET `phaseMask`=65535 WHERE `guid`=1441349 AND `id`=77020;
DELETE FROM `creature` WHERE `guid` IN (610112415,610112416) AND `id`=77020;
