-- Rollback for 2026_09_28_12 (rows dumped before the fix).
DELETE FROM `spell_script_names` WHERE `spell_id`=156304 AND `ScriptName`='spell_quest_frostfire_ridge_spear_throw';
REPLACE INTO `creature_template` VALUES (77111,0,0,53708,0,0,0,'Thunderlord Sky Rider','','','',0,91,92,5,0,16,0,0,1,1.35714,1.14286,1,0,0,1,2000,2000,1,1,1,33587200,2099200,0,0,0,0,0,0,0,0,7,0,0,77111,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'SmartAI',0,4,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,'',19342);
UPDATE `creature` SET `unit_flags`=33587200 WHERE `id`=77111;
