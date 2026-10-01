-- Rollback of 2026_09_30_08_world_dark_side_of_the_moon_yrel_gossip.sql (rows 0-4 and 12 as after 2026_09_30_05)
DELETE FROM `smart_scripts` WHERE `entryorguid`=76290 AND `source_type`=0 AND `id` IN (0,1,2,3,4,12,13,14,15,16);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(76290,0,0,0,10,0,100,1,1,10,8000,8000,53,1,762900,0,0,0,0,1,0,0,0,0,0,0,0,'On player in range, run'),
(76290,0,1,0,10,0,100,1,1,10,8000,8000,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'On player in range talk'),
(76290,0,2,0,40,0,100,1,4,0,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'On waypoint reached talk'),
(76290,0,3,0,40,0,100,1,4,0,0,0,33,73313,0,0,0,0,0,18,20,0,0,0,0,0,0,'On waypoint reached give killcredit'),
(76290,0,4,0,40,0,100,1,4,0,0,0,45,0,1,0,0,0,0,11,76268,100,0,0,0,0,0,'On waypoint Set data 1 on Nerzhul'),
(76290,0,12,0,40,0,100,0,4,0,0,0,41,120000,0,0,0,0,0,1,0,0,0,0,0,0,0,'Yrel - On waypoint 4 reached - Despawn in 2 min (scene reset)');
UPDATE `creature_template` SET `npcflag`=`npcflag`&~1, `gossip_menu_id`=0 WHERE `entry`=76290 AND `gossip_menu_id`=910290;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=910290;
DELETE FROM `gossip_menu_option` WHERE `menu_id`=910290;
DELETE FROM `gossip_menu` WHERE `entry`=910290;
DELETE FROM `npc_text` WHERE `ID`=910290;
