-- Rollback for 2026_09_28_23_world_shadowmoon_round2_corrections.sql
--
-- Puts the loot chances back the way 21 left them (+50), restores the 18
-- credits to their useless target 23, and makes Gidwin non-gossipable again.
-- --------------------------------------------------------------------------

START TRANSACTION;

-- 1. loot signs as 21 had them
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=50 WHERE `Entry`=6720 AND `Item`=114625;
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=50 WHERE `Entry`=6719 AND `Item`=114876;

UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=50 WHERE `Entry`=82328 AND `Item`=113192;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=50 WHERE `Entry`=80018 AND `Item`=113192;

-- 2. credits back onto the summoner NPC, where they did nothing
UPDATE `smart_scripts` SET `target_type`=23, `target_param1`=0, `target_param2`=0
  WHERE source_type=9 AND entryorguid=7626505 AND action_type=33 AND action_param1=76256;

DELETE FROM `smart_scripts` WHERE source_type=9 AND entryorguid=7626505
  AND action_type=33 AND action_param1=76995;

INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(7626501,9,1,0,0,0,100,0,0,0,0,0,33,76265,0,0,0,0,0,23,0,0,0,0,0,0,0,'Фиона - Kill Credit'),
(7626502,9,1,0,0,0,100,0,0,0,0,0,33,76265,0,0,0,0,0,23,0,0,0,0,0,0,0,'Фиона - Kill Credit'),
(7626503,9,1,0,0,0,100,0,0,0,0,0,33,76265,0,0,0,0,0,23,0,0,0,0,0,0,0,'Фиона - Kill Credit'),
(7626504,9,1,0,0,0,100,0,0,0,0,0,33,76265,0,0,0,0,0,23,0,0,0,0,0,0,0,'Фиона - Kill Credit'),
(7626505,9,1,0,0,0,100,0,0,0,0,0,33,76265,0,0,0,0,0,23,0,0,0,0,0,0,0,'Фиона - Kill Credit');

-- 3. Gidwin back to no gossip
UPDATE `creature_template` SET `gossip_menu_id`=0 WHERE `entry`=80862;
UPDATE `creature_template` SET `npcflag`=0 WHERE `entry`=80862;

DELETE FROM `gossip_menu_option` WHERE `menu_id`=910012;
DELETE FROM `gossip_menu` WHERE `entry`=910012;
DELETE FROM `npc_text` WHERE `ID`=910012;

COMMIT;
