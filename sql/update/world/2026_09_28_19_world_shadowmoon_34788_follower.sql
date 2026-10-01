-- Shadowmoon Valley - quest 34788 'Friend of the Exarchs'.
--
-- Objective 83451 'Choose a Follower' is internal-only credit that retail gives
-- through the three 'Choose Follower: ...' spells (171655 Rangari Chel, 171656
-- Apprentice Artificer Andren, 171657 Vindicator Onaala). Those chain to
-- 243772/243725/243727, which are the spells actually carrying the 83451 kill
-- credit. In retail the choice is a client-side gossip menu, so the world DB has
-- no record of who casts them - the exarch just has a menu with three options.
--
-- This core drives NPC -> spell through SmartAI, the same way 76204 casts 153951
-- from gossip 16242, so that is how the options are built here: gossip select
-- (event 62) has the player cast the matching spell and then hands out the
-- 83451 credit. 80079 also needs the gossip flag next to its questgiver flag.
--
-- text_id 24819 is the exarch menu text already used by 80076.
-- --------------------------------------------------------------------------

START TRANSACTION;

DELETE FROM `gossip_menu_option` WHERE `menu_id`=17120;
DELETE FROM `gossip_menu` WHERE `entry`=17120;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80079 AND `source_type`=0;

UPDATE `creature_template` SET `npcflag`=(`npcflag`|1), `gossip_menu_id`=17120 WHERE `entry`=80079 AND (`npcflag`&1)=0;

INSERT INTO `gossip_menu` (`entry`,`text_id`) VALUES (17120,24819);

INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES
(17120,0,0,'Vindicator Maraad will be my follower.',0,0,0,0,0,0,''),
(17120,1,0,'Apprentice Artificer Andren will be my follower.',0,0,0,0,0,0,''),
(17120,2,0,'Rangari Chel will be my follower.',0,0,0,0,0,0,'');

INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(80079,0,0,1,62,0,100,0,17120,0,0,0,85,171655,1,0,0,0,0,7,0,0,0,0,0,0,0,'Choose Follower - cast 171655'),
(80079,0,1,0,62,0,100,0,17120,0,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Choose a Follower - give credit'),
(80079,0,2,3,62,0,100,0,17120,1,0,0,85,171656,1,0,0,0,0,7,0,0,0,0,0,0,0,'Choose Follower - cast 171656'),
(80079,0,3,0,62,0,100,0,17120,1,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Choose a Follower - give credit'),
(80079,0,4,5,62,0,100,0,17120,2,0,0,85,171657,1,0,0,0,0,7,0,0,0,0,0,0,0,'Choose Follower - cast 171657'),
(80079,0,5,0,62,0,100,0,17120,2,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Choose a Follower - give credit');

COMMIT;
