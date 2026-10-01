-- Shadowmoon Valley - quest 34788 'Friend of the Exarchs', option labels.
--
-- 2026_09_28_19 built the three gossip options and paired them with the three
-- 'Choose Follower' spells. The spell pairing was right, but two of the option
-- labels were not:
--
--   id 0 -> 171655, label said 'Vindicator Maraad'
--   id 2 -> 171657, label said 'Rangari Chel'
--
-- Spell.dbc (data/dbc/enUS/Spell.dbc) says:
--   171655 = Choose Follower: Rangari Chel
--   171656 = Choose Follower: Apprentice Artificer Andren
--   171657 = Choose Follower: Vindicator Onaala
--
-- so option 0 belongs to Rangari Chel, option 1 to Andren (already correct) and
-- option 2 to Vindicator Onaala. Maraad is not one of these three followers,
-- which is why it showed up in the first pass. Only the two labels change here;
-- the spell ids, the menu and the SmartAI stay exactly as 19 left them.
-- --------------------------------------------------------------------------

START TRANSACTION;

UPDATE `gossip_menu_option` SET `option_text`='Rangari Chel will be my follower.' WHERE `menu_id`=17120 AND `id`=0;
UPDATE `gossip_menu_option` SET `option_text`='Vindicator Onaala will be my follower.' WHERE `menu_id`=17120 AND `id`=2;

COMMIT;
