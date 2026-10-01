-- Rollback for 2026_09_28_22_world_shadowmoon_34788_follower_labels.sql
--
-- Restores the two option labels to what 2026_09_28_19 left in place.
-- --------------------------------------------------------------------------

START TRANSACTION;

UPDATE `gossip_menu_option` SET `option_text`='Vindicator Maraad will be my follower.' WHERE `menu_id`=17120 AND `id`=0;
UPDATE `gossip_menu_option` SET `option_text`='Rangari Chel will be my follower.' WHERE `menu_id`=17120 AND `id`=2;

COMMIT;
