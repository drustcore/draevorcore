-- Tricks of the Trade (37062 Horde / 37088 Alliance): "Trader Roused" (87254) with the Mug of Rousing Coffee
-- (118418 -> 174569 Rouse Trader, explicit target).
-- The spell's script (spell_GarrisonRouseTrader) only accepted vendors. The Horde's sleeping trader Ribchewer (86776)
-- is one, but a non-vendor Pyxni Pennypocket (87263) stands next to his spot in the Frostwall Trading Post and players
-- splash her -> "Invalid target". The Alliance's trader in the reference, Trader Yula (87289), is not spawned at all;
-- the sleeping trader at the Lunarfall Trading Post is Pyxni (87290, Sleep Zzz aura), not a vendor either, so the
-- Alliance quest could not be done. As in the reference, the target check is now done by conditions (source 17):
-- Ribchewer, Trader Yula and both Pyxni. Ribchewer keeps his SmartAI (credit, line, wakes up); Pyxni and Yula get the
-- same credit and wake up (Sleep Zzz removed).
-- Rollback: 2026_09_30_16_world_tricks_of_the_trade_rouse_rollback.sql
DELETE FROM `spell_script_names` WHERE `spell_id`=174569 AND `ScriptName`='spell_GarrisonRouseTrader';
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=174569;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(17,0,174569,0,0,31,1,3,86776,0,0,0,'','Rouse Trader - Ribchewer (Horde)'),
(17,0,174569,0,1,31,1,3,87289,0,0,0,'','Rouse Trader - Trader Yula (Alliance)'),
(17,0,174569,0,2,31,1,3,87263,0,0,0,'','Rouse Trader - Pyxni Pennypocket (Frostwall)'),
(17,0,174569,0,3,31,1,3,87290,0,0,0,'','Rouse Trader - Pyxni Pennypocket (Lunarfall, asleep)');
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (87263,87290,87289) AND `AIName`='' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (87263,87290,87289) AND `source_type`=0;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(87263,0,0,1,8,0,100,0,174569,0,0,0,33,87254,0,0,0,0,0,7,0,0,0,0,0,0,0,'Pyxni Pennypocket - On Rouse Trader - Credit Trader Roused'),
(87263,0,1,0,61,0,100,0,0,0,0,0,28,84186,0,0,0,0,0,1,0,0,0,0,0,0,0,'Pyxni Pennypocket - Link - Remove Sleep Zzz'),
(87290,0,0,1,8,0,100,0,174569,0,0,0,33,87254,0,0,0,0,0,7,0,0,0,0,0,0,0,'Pyxni Pennypocket - On Rouse Trader - Credit Trader Roused'),
(87290,0,1,0,61,0,100,0,0,0,0,0,28,84186,0,0,0,0,0,1,0,0,0,0,0,0,0,'Pyxni Pennypocket - Link - Remove Sleep Zzz'),
(87289,0,0,1,8,0,100,0,174569,0,0,0,33,87254,0,0,0,0,0,7,0,0,0,0,0,0,0,'Trader Yula - On Rouse Trader - Credit Trader Roused'),
(87289,0,1,0,61,0,100,0,0,0,0,0,91,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Trader Yula - Link - Stand up');
