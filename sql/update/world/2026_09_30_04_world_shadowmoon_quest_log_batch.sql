-- Shadowmoon Valley (Alliance) - quest log reported by the user (Wowz, draenei 100, garrison level 3):
-- Pale Moonlight, Cooking With Unstable Herbs, Friend of the Exarchs, Harbingers of the Void,
-- Wanted: Maa'run's Hoof, Ominous Portents. Checked one by one (tools/garrison_audit/objective_credit_check.py,
-- starters/enders/spawns/phases against the LegionCore dump). Fixed here:
--
-- 1) Ominous Portents (33112): its only objective, 72907 'All-Seeing Eye compelled', had no credit source at all.
--    Retail runs it as a vehicle scene (146304 'Summon Vehicle' -> 72906 'Demon Compulsion', 146420 'Scripture of
--    Elune', 146482-146525 'Scripture 1-5', 148754 'Play Scene' = SPELL_EFFECT_PLAY_SCENE 198); nothing in the DB
--    starts it and effect 198 is EffectNULL in this core. Khadgar (77184, giver and ender, Starfall Outpost, next
--    to the objective POI) gets a gossip option while the quest is taken and not complete that credits 72907.
--    Menu 7742 is used by this Khadgar only.
--
-- 2) Pale Moonlight (35174): complete but not handable. The ender Vindicator Maraad (79457) is spawned only on the
--    level 1 Lunarfall map 1158; at garrison level 2 (1331) and 3 (1159) there is no Maraad. The quest's own
--    turn-in POIs for the level 2/3 garrison world map areas (974, 975, 991) put him at (1935, 340), next to Baros
--    Alexston, so he is spawned there on both maps. Z from the .mmtile navmesh (tools/garrison_audit/
--    fix_2026_09_25/heights/navmesh_height.py): 1159 floor 90.63 (Trader Araanda / Baros stand at 90.49 there);
--    1331 has no polygon on the exact point, nearest walkable spot 0.5 yd away at 89.03.
--
-- 3) Friend of the Exarchs (34788): Exarch Naielle's (80079) three follower options worked on paper, but the
--    window stayed open (looked like nothing happened), the rows were "linked" to type 62 events (link ignored),
--    and the options stayed after the choice, so a second follower spell could be cast. Each option is now
--    cast -> credit 83451 -> close gossip, shown only while 34788 is taken and not complete.
--
-- Checked and left alone:
--   * Wanted: Maa'run's Hoof (33836): Orrin (82227) is spawned at The Draakorium exactly as in the reference,
--     questgiver+vendor, always visible, and is the quest ender - the turn-in works.
--   * Harbingers of the Void (33793): the three Essences (76209/74519/76210) are spawned in Anguish Fortress as
--     in the reference, attackable, 180 s respawn; the ender Prophet Velen (77282) is spawned next to the giver.
--   * Cooking With Unstable Herbs (33788): QUEST_FLAGS_AUTOCOMPLETE (2026_09_30_03) only applies before the quest is
--     taken (Player::CanCompleteQuest -> CanTakeQuest), so a copy already in the log has to be abandoned and taken
--     again from Fiona, or completed with .quest complete 33788.
--
-- Rollback: 2026_09_30_04_world_shadowmoon_quest_log_batch_rollback.sql

-- 1) Ominous Portents
DELETE FROM `gossip_menu_option` WHERE `menu_id`=7742 AND `id`=1;
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES
(7742,1,0,'Use the blessed water and the scripture of Elune to compel the All-Seeing Eye.',0,0,0,0,0,0,'');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=7742 AND `SourceEntry`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,7742,1,0,0,9,0,33112,0,0,0,0,'','Khadgar - compel option while 33112 is taken'),
(15,7742,1,0,0,28,0,33112,0,0,1,0,'','Khadgar - compel option until 33112 is complete');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=77184 AND `AIName`='' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=77184 AND `source_type`=0;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(77184,0,0,1,62,0,100,0,7742,1,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Archmage Khadgar - On gossip 7742/1 - Close gossip'),
(77184,0,1,0,61,0,100,0,0,0,0,0,33,72907,0,0,0,0,0,7,0,0,0,0,0,0,0,'Archmage Khadgar - Link - Credit ''All-Seeing Eye compelled''');

-- 2) Pale Moonlight
DELETE FROM `creature` WHERE `guid` IN (90040464,90040465);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040464,79457,1331,7078,7211,3,65535,0,0,0,0,1935.0,340.5,89.03,6.02785,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040465,79457,1159,7078,7086,3,65535,0,0,0,0,1935.5,339.0,90.49,6.02785,300,0,0,0,0,0,0,0,0,0,0,0,0,0);

-- 3) Friend of the Exarchs
DELETE FROM `smart_scripts` WHERE `entryorguid`=80079 AND `source_type`=0 AND `id` BETWEEN 0 AND 8;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(80079,0,0,1,62,0,100,0,17120,0,0,0,85,171655,1,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - On gossip 17120/0 - Invoker cast Choose Follower: Rangari Chel'),
(80079,0,1,2,61,0,100,0,0,0,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - Link - Credit ''Choose a Follower'''),
(80079,0,2,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - Link - Close gossip'),
(80079,0,3,4,62,0,100,0,17120,1,0,0,85,171656,1,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - On gossip 17120/1 - Invoker cast Choose Follower: Apprentice Artificer Andren'),
(80079,0,4,5,61,0,100,0,0,0,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - Link - Credit ''Choose a Follower'''),
(80079,0,5,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - Link - Close gossip'),
(80079,0,6,7,62,0,100,0,17120,2,0,0,85,171657,1,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - On gossip 17120/2 - Invoker cast Choose Follower: Vindicator Onaala'),
(80079,0,7,8,61,0,100,0,0,0,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - Link - Credit ''Choose a Follower'''),
(80079,0,8,0,61,0,100,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Naielle - Link - Close gossip');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=17120 AND `SourceEntry` IN (0,1,2);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,17120,0,0,0,9,0,34788,0,0,0,0,'','Exarch Naielle - follower choice while 34788 is taken'),
(15,17120,0,0,0,28,0,34788,0,0,1,0,'','Exarch Naielle - follower choice until 34788 is complete'),
(15,17120,1,0,0,9,0,34788,0,0,0,0,'','Exarch Naielle - follower choice while 34788 is taken'),
(15,17120,1,0,0,28,0,34788,0,0,1,0,'','Exarch Naielle - follower choice until 34788 is complete'),
(15,17120,2,0,0,9,0,34788,0,0,0,0,'','Exarch Naielle - follower choice while 34788 is taken'),
(15,17120,2,0,0,28,0,34788,0,0,1,0,'','Exarch Naielle - follower choice until 34788 is complete');
