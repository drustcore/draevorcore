-- The Eldest (32795): "Hatock the Gronnmaster slain" (74006).
-- Hatock spawned IMMUNE_TO_PC | IMMUNE_TO_NPC and nothing ever lifted it, so players could not attack him: Grulloc
-- sends him data 4 at 85% health, but Hatock had no handler for it (the reference only walks him along a path that
-- exists nowhere, then despawns him), and his combat abilities (Bolas, Giant-felling Cleave) were never used.
-- He is now a normal attackable enemy (killing him gives the credit), and when Grulloc drops below 85% he yells and
-- joins the fight on his own. If Hatock is not around, killing Grulloc still gives the credit (Grulloc's death event).
-- Grulloc (70863) made himself IMMUNE_TO_PC on every reset and only Ga'nar's option (2026_09_30_11) lifted it, so after
-- every restart, evade or respawn he was unattackable until someone chose that option again. The reference releases him
-- through a scene whose paths do not exist; he is now always attackable. Ga'nar's option still gives 'Confront Hatock'.
-- The yell uses the reference voice line 41898 (text translated from the reference).
-- Rollback: 2026_09_30_12_world_the_eldest_hatock_rollback.sql
UPDATE `creature_template` SET `unit_flags`=`unit_flags` & ~768 WHERE `entry`=74006;
DELETE FROM `smart_scripts` WHERE `entryorguid`=70863 AND `source_type`=0 AND `id`=6 AND `action_type`=18;

DELETE FROM `creature_text` WHERE `entry`=74006 AND `groupid`=2;
INSERT INTO `creature_text` (`entry`,`groupid`,`id`,`text`,`type`,`language`,`probability`,`emote`,`duration`,`sound`,`comment`) VALUES
(74006,2,0,'If you had joined the Iron Horde, I would not have to kill you.',14,0,100,22,0,41898,'Hatock the Gronnmaster - joins the Grulloc fight');
DELETE FROM `smart_scripts` WHERE (`entryorguid`=74006 AND `source_type`=0 AND `id` IN (2,3)) OR (`entryorguid`=7400600 AND `source_type`=9);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(74006,0,2,0,38,0,100,0,4,4,0,0,80,7400600,2,0,0,0,0,1,0,0,0,0,0,0,0,'Hatock - On data 4 4 (Grulloc below 85%) - Run action list'),
(7400600,9,0,0,0,0,100,0,0,0,0,0,1,2,0,0,0,0,0,1,0,0,0,0,0,0,0,'Hatock - Yell line 2'),
(7400600,9,1,0,0,0,100,0,0,0,0,0,49,0,0,0,0,0,0,21,100,0,0,0,0,0,0,'Hatock - Attack the closest player');
