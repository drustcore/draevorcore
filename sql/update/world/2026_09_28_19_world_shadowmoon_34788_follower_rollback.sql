-- Rollback for 2026_09_28_19_world_shadowmoon_34788_follower.sql
--
-- 80079 had no gossip flag, no menu and no SmartAI, so all of it goes away.

START TRANSACTION;

DELETE FROM `gossip_menu_option` WHERE `menu_id`=17120;
DELETE FROM `gossip_menu` WHERE `entry`=17120;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80079 AND `source_type`=0;
UPDATE `creature_template` SET `npcflag`=(`npcflag`&~1), `gossip_menu_id`=0 WHERE `entry`=80079;

COMMIT;
