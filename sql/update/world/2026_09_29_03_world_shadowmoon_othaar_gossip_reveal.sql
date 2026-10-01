-- Shadowmoon Valley - The Traitor's True Name (34792): talking to Othaar.
--
-- 2026_09_29_02 starts the reveal when the player walks up to the Exarch's Rise
-- Othaar (OOC_LOS, 25 yd). Players go and talk to him instead, and the gossip
-- did nothing. Talking to him now runs the same reveal list (8007601), under the
-- same two conditions: the quest is taken and the player is on the Exarch's Rise
-- (area 7121), so the council Othaar in Elodor (area 7116) is unaffected.
-- --------------------------------------------------------------------------

START TRANSACTION;

DELETE FROM `smart_scripts` WHERE `entryorguid`=80076 AND `source_type`=0 AND `id`=6;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(80076,0,6,0,64,0,100,0,0,0,0,0,80,8007601,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - On Gossip Hello - Reveal (Exarch''s Rise only)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=7 AND `SourceEntry`=80076 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,7,80076,0,0,9,0,34792,0,0,0,0,'','Exarch Othaar - reveal on gossip: The Traitor''s True Name taken'),
(22,7,80076,0,0,23,0,7121,0,0,0,0,'','Exarch Othaar - reveal on gossip: player on the Exarch''s Rise');

COMMIT;
