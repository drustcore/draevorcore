--
-- Garrison shipyard (6.2) - world data for the core changes of 2026-10-28.
--
-- 1. Fleet Command Table (94399): script npc_FleetCommandTable (now handles gossip hello/select and opens the
--    naval mission UI), gossip menu 18536 with its single option (icon 27), mission NPC flag (npcflag2 64) and
--    unit_flags 768 (immune to PC/NPC; the old value was a copy of type_flags).
-- 2. Ship builders - Merreck Vonder <Shipyard Foreman> (93822, Alliance), Rolosh Wavechaser <Shipyard Foreman>
--    (94789, Horde), Yanas Seastrike <Shipwright> (95002, Alliance) and Solog Roark <The Iron Shipwright> (94429):
--    gossip + shipment crafter flags and script npc_ShipyardForeman_Garr, which lists the ships to build and opens
--    the work order UI. Level 100 (they were level 1). Any of them can be spawned as the ship builder.
--
-- Spawns are NOT part of this file: no source available here has positions for the shipyard maps 1473
-- (Alliance) / 1474 (Horde). Place them in game, see tools/garrison_audit/shipyard_2026_10_28/SHIPYARD.md.
--
-- Idempotent. Rollback: 2026_10_28_00_world_garrison_shipyard_rollback.sql
--

UPDATE `creature_template`
   SET `npcflag` = 1, `npcflag2` = 64, `unit_flags` = 768, `gossip_menu_id` = 18536,
       `minlevel` = 100, `maxlevel` = 100, `ScriptName` = 'npc_FleetCommandTable'
 WHERE `entry` = 94399;

DELETE FROM `gossip_menu` WHERE `entry` = 18536;
INSERT INTO `gossip_menu` (`entry`, `text_id`) VALUES (18536, 6957);

DELETE FROM `gossip_menu_option` WHERE `menu_id` = 18536;
INSERT INTO `gossip_menu_option`
    (`menu_id`, `id`, `option_icon`, `option_text`, `option_id`, `npc_option_npcflag`, `action_menu_id`, `action_poi_id`, `box_coded`, `box_money`, `box_text`) VALUES
    (18536, 0, 27, 'Greetings and salutations, hero!  I have the latest news from both continents and points beyond for your consideration.', 1, 1, 0, 0, 0, 0, '');

UPDATE `creature_template`
   SET `npcflag` = (`npcflag` | 1 | 2), `npcflag2` = 32,
       `minlevel` = 100, `maxlevel` = 100, `ScriptName` = 'npc_ShipyardForeman_Garr'
 WHERE `entry` IN (93822, 94789, 95002, 94429);
