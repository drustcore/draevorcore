--
-- Rollback of 2026_10_28_00_world_garrison_shipyard.sql
--
-- Restores the values of the Hellscream world dump (drustcore/Draenor-Core sql/base/worldlive), which this
-- database comes from. If your live values were different, use the backup taken before applying
-- (tools/garrison_audit/shipyard_2026_10_28/SHIPYARD.md, "Backup").
--

UPDATE `creature_template`
   SET `npcflag` = 1, `npcflag2` = 64, `unit_flags` = 1611792400, `gossip_menu_id` = 18536,
       `minlevel` = 100, `maxlevel` = 100, `ScriptName` = 'npc_FleetCommandTable'
 WHERE `entry` = 94399;

-- gossip_menu 18536 / its option are the dump's values and stay

UPDATE `creature_template`
   SET `npcflag` = 2, `npcflag2` = 0, `minlevel` = 1, `maxlevel` = 1, `ScriptName` = ''
 WHERE `entry` IN (93822, 94789, 95002, 94429);
