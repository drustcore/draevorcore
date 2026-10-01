-- Rollback of 2026_09_30_16_world_tricks_of_the_trade_rouse.sql
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=174569;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (87263,87290,87289) AND `source_type`=0;
UPDATE `creature_template` SET `AIName`='' WHERE `entry` IN (87263,87290,87289) AND `AIName`='SmartAI';
DELETE FROM `spell_script_names` WHERE `spell_id`=174569 AND `ScriptName`='spell_GarrisonRouseTrader';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (174569,'spell_GarrisonRouseTrader');
