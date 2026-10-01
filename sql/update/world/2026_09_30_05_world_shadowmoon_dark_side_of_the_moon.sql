-- Shadowmoon Valley - The Dark Side of the Moon (34054 / 35093): "Arkeddon is not where I am".
-- Objectives: 73313 'Find Velen and Yrel at the Terrace of the Stars', then kill Arkeddon (74632). Arkeddon has no
-- spawn anywhere (none in the LegionCore dump either): he is summoned during the Terrace of the Stars scene. Here
-- that scene is Yrel (76290): player within 10 yd -> path 762900 -> at point 4 credit 73313 + data 1 to Ner'zhul
-- (76268) -> his list 762680 summons Arkeddon at (700.5, 193.2, 90.6). Three things kept it from ever happening:
--
-- 1) Every scene NPC (Yrel, Velen 76750, Ner'zhul, Grommash 76278) applies 92284 'Apply Quest Invis Zone 1'
--    (invisibility type 7) on reset, and nothing gave the player the matching detection, so the player never saw
--    Yrel and never walked up to her. spell_area now gives 49416 'Generic Quest Invisibility Detection 1'
--    (detect invisibility type 7 only) at the Terrace of the Stars (6872) while either quest is taken.
-- 2) Arkeddon's template has unit_flags 33600 (IMMUNE_TO_PC | IMMUNE_TO_NPC ...) and nothing removed it, so the
--    summoned boss could not be attacked. The reference removes them from his own SmartAI (event 1 -> action 19
--    33600); same here, 8 s after the summon, plus his 'The void... HUNGERS!' line.
-- 3) Yrel's "player in range" events were repeatable every 8 s and restart path 762900, so a player following her
--    kept sending her back to point 1. They run once per spawn now (reference: event_flags 1), and she despawns
--    2 min after point 4 (her later paths 762901/762903 do not exist) so the scene resets for the next player.
--
-- Also removed: ten Shadowmoon Valley spawns that sat on map 1152 (FWHordeGarrisonLevel1, Frostwall) at Terrace of
-- the Stars / Embaari / Karabor coordinates with zone/area 0 - nine are copies of existing map 1116 spawns, the
-- tenth (Yrel 73395 at 531,-1227) was unreachable there as well. A GM ".go creature" to these NPCs could land on
-- 1152 in empty space, which is where the user was standing (characters.map = 1152, 896,155).
--
-- Rollback: 2026_09_30_05_world_shadowmoon_dark_side_of_the_moon_rollback.sql

-- 1) see the scene NPCs while on the quest
DELETE FROM `spell_area` WHERE `spell`=49416 AND `area`=6872 AND `quest_start` IN (34054,35093);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`) VALUES
(49416,6872,34054,0,0,0,2,1,10,11),
(49416,6872,35093,0,0,0,2,1,10,11);

-- 2) Arkeddon attackable after the summon
DELETE FROM `smart_scripts` WHERE `entryorguid`=74632 AND `source_type`=0 AND `id` IN (4,5);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(74632,0,4,0,54,0,100,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Arkeddon - On just summoned - Say ''The void... HUNGERS!'''),
(74632,0,5,0,1,0,100,1,8000,8000,0,0,19,33600,0,0,0,0,0,1,0,0,0,0,0,0,0,'Arkeddon - OOC 8 s after spawn - Remove unit flags 33600 (attackable)');

-- 3) Yrel's scene once per spawn, reset after it
UPDATE `smart_scripts` SET `event_flags`=`event_flags`|1 WHERE `entryorguid`=76290 AND `source_type`=0 AND `id` IN (0,1) AND `event_type`=10;
DELETE FROM `smart_scripts` WHERE `entryorguid`=76290 AND `source_type`=0 AND `id`=12;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(76290,0,12,0,40,0,100,0,4,0,0,0,41,120000,0,0,0,0,0,1,0,0,0,0,0,0,0,'Yrel - On waypoint 4 reached - Despawn in 2 min (scene reset)');

-- stray map 1152 copies
DELETE FROM `creature` WHERE `map`=1152 AND `guid` IN (10642762,10642763,10643298,10643299,10643307,10643309,10643310,10643311,10656541,10656542);
