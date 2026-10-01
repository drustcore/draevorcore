-- Rollback of 2026_09_30_13_world_cut_em_out_clefthoof_click.sql
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~16777216 WHERE `entry`=72162;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=72162;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=72162;
DELETE FROM `smart_scripts` WHERE `entryorguid`=72162 AND `source_type`=0 AND `id`=3;
