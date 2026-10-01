DELETE FROM `creature_text` WHERE `entry`=76204 AND `groupid` BETWEEN 4 AND 18;
UPDATE `creature_text` SET `groupid`=0 WHERE `entry`=76204 AND `groupid`=`id` AND `id` BETWEEN 1 AND 3;
UPDATE `locales_creature_text` SET `textGroup`=0 WHERE `entry`=76204 AND `textGroup`=`id` AND `id` BETWEEN 1 AND 3;

DELETE FROM `smart_scripts` WHERE `entryorguid`=76204 AND `source_type`=0 AND `id` BETWEEN 4 AND 30;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(76204,0,4,0,19,0,100,0,33788,0,0,0,1,3,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Say Line Event'),
(76204,0,5,0,62,0,100,0,16242,0,0,0,85,153951,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Invoker Cast');

UPDATE `gameobject_template` SET `AIName`='' WHERE `entry` IN (225955,226001,226002,225941,225943,225942);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (225955,226001,226002,225941,225943,225942) AND `source_type`=1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (225955,226001,226002,225941,225943,225942) AND `SourceId`=1;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (16242,910012) AND `SourceEntry`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80862 AND `source_type`=0 AND `id`=2;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (153928,153932,153934,153970);
