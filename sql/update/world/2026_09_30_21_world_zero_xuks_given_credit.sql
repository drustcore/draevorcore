-- Zero Xuks Given (35247): "Speak to Bony Xuk" (84748) did not count for players.
-- The credit only came from the scene spell 171501 (Play Client-Side Scene: Bony Xuk vs. Magnaron, effect 2 kill
-- credit 84748) cast from Bony Xuk's option (2026_09_30_11); its scene aura (430) is not implemented here. Players also
-- talked to the Spirit of Bony Xuk standing in front of them, which is only the turn-in.
-- Both now give the credit directly while the quest is in progress: Bony Xuk's option (next to the scene), and talking
-- to the spirit (then the quest can be turned in to it right away).
-- Rollback: 2026_09_30_21_world_zero_xuks_given_credit_rollback.sql
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=85980 AND `AIName`='' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE (`entryorguid`=84748 AND `source_type`=0 AND `id`=2) OR (`entryorguid`=85980 AND `source_type`=0);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(84748,0,2,0,62,0,100,0,16886,0,0,0,33,84748,0,0,0,0,0,7,0,0,0,0,0,0,0,'Bony Xuk - On gossip 16886/0 - Credit Speak to Bony Xuk'),
(85980,0,0,0,64,0,100,0,0,0,0,0,33,84748,0,0,0,0,0,7,0,0,0,0,0,0,0,'Spirit of Bony Xuk - On hello - Credit Speak to Bony Xuk (Zero Xuks Given)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=85980 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,85980,0,0,9,0,35247,0,0,0,0,'','Spirit of Bony Xuk - credit while Zero Xuks Given is taken'),
(22,1,85980,0,0,28,0,35247,0,0,1,0,'','Spirit of Bony Xuk - credit until Zero Xuks Given is complete');
