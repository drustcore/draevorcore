-- Rollback of 2026_09_30_04_world_shadowmoon_quest_log_batch.sql
DELETE FROM `gossip_menu_option` WHERE `menu_id`=7742 AND `id`=1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=7742 AND `SourceEntry`=1;
DELETE FROM `smart_scripts` WHERE `entryorguid`=77184 AND `source_type`=0;
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=77184;

DELETE FROM `creature` WHERE `guid` IN (90040464,90040465);

DELETE FROM `smart_scripts` WHERE `entryorguid`=80079 AND `source_type`=0 AND `id` BETWEEN 0 AND 8;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(80079,0,0,1,62,0,100,0,17120,0,0,0,85,171655,1,0,0,0,0,7,0,0,0,0,0,0,0,'Choose Follower - cast 171655'),(80079,0,1,0,62,0,100,0,17120,0,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Choose a Follower - give credit'),(80079,0,2,3,62,0,100,0,17120,1,0,0,85,171656,1,0,0,0,0,7,0,0,0,0,0,0,0,'Choose Follower - cast 171656'),(80079,0,3,0,62,0,100,0,17120,1,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Choose a Follower - give credit'),(80079,0,4,5,62,0,100,0,17120,2,0,0,85,171657,1,0,0,0,0,7,0,0,0,0,0,0,0,'Choose Follower - cast 171657'),(80079,0,5,0,62,0,100,0,17120,2,0,0,33,83451,0,0,0,0,0,7,0,0,0,0,0,0,0,'Choose a Follower - give credit');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=17120 AND `SourceEntry` IN (0,1,2);
