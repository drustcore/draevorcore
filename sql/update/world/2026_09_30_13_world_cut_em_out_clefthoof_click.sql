-- Cut 'Em Out! (36516): Pristine Clefthoof Hides.
-- The Wooly Clefthoofs (72162) lie in permanent feign death and cannot be attacked (same in the reference); the hides
-- come from Gaoda's Skinning Knife (116246 -> 171204 Remove Hide, 2026_09_30_11). Players reported the knife still gave
-- nothing: Remove Hide only reaches 1 yd past the clefthoof's edge (fixed in hotfixes 2026_09_30_01). As a fallback the
-- clefthoofs can now also be right-clicked while the quest is in progress (same as the Ravager Grubs in Baby Bird):
-- the click gives a hide and the clefthoof leaves (respawns in 5 minutes), exactly like the knife.
-- Rollback: 2026_09_30_13_world_cut_em_out_clefthoof_click_rollback.sql
UPDATE `creature_template` SET `npcflag`=`npcflag` | 16777216 WHERE `entry`=72162;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=72162;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (72162,175534,0,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=72162;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,72162,175534,0,0,9,0,36516,0,0,0,0,'','Wooly Clefthoof - click while Cut ''Em Out! is taken'),
(18,72162,175534,0,0,28,0,36516,0,0,1,0,'','Wooly Clefthoof - click until Cut ''Em Out! is complete');
DELETE FROM `smart_scripts` WHERE `entryorguid`=72162 AND `source_type`=0 AND `id`=3;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(72162,0,3,2,73,0,100,0,0,0,0,0,56,116195,1,0,0,0,0,7,0,0,0,0,0,0,0,'Wooly Clefthoof - On spellclick - Give Pristine Clefthoof Hide (then despawn via id 2)');
