-- Shredder vs. Saberon (33663 Horde / 36439 Alliance): "Shred the vine barrier and enter the saberon camp" (82369).
-- The Strong Vine Barricade (235381, 1 spawn at the camp) is locked by lock 2207, which only the Mechashredder 5000's
-- "Open Method and Validate" (167416) opens; its use spell 170329 is a dummy "Riding Shredder Check" nothing handles,
-- and no script gives 82369 (same in the reference). The Mechashredder comes from the Lumber Yard outpost, but the
-- quest has no outpost requirement, so players without one (or with the shredder) could never finish it.
-- The barricade is now unlocked and clicking it while on the quest gives the credit. The Hardened Thornvine treasure
-- barriers (233138) keep lock 2207.
-- Rollback: 2026_09_30_17_world_shredder_vs_saberon_barricade_rollback.sql
UPDATE `gameobject_template` SET `data0`=0, `AIName`='SmartGameObjectAI' WHERE `entry`=235381 AND `data0`=2207;
DELETE FROM `smart_scripts` WHERE `entryorguid`=235381 AND `source_type`=1;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(235381,1,0,0,64,0,100,0,1,0,0,0,33,82369,0,0,0,0,0,7,0,0,0,0,0,0,0,'Strong Vine Barricade - On use - Credit Shred the vine barrier');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=235381 AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,235381,1,0,9,0,33663,0,0,0,0,'','Strong Vine Barricade - credit while Shredder vs. Saberon (Horde) is taken'),
(22,1,235381,1,1,9,0,36439,0,0,0,0,'','Strong Vine Barricade - credit while Shredder vs. Saberon (Alliance) is taken');
