-- Cut 'Em Out! (36516): Sootweed Pitch (116351), 15 needed.
-- It grows in the Sootstained ogres' camp in retail (reference GO loot 235888, but that object has no template or spawn
-- anywhere), so 2026_09_30_11 made the ogres drop it at 60%. With the map area missing (fixed in 2026_09_30_15) players
-- could not tell where to get it; the drop is now certain (1-2 per ogre), and the ogres' tooltips list it while the
-- Wooly Clefthoofs' no longer do (they only give hides).
-- Rollback: 2026_09_30_14_world_cut_em_out_sootweed_rollback.sql
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-100 WHERE `entry` IN (72833,72752,73490,73698) AND `item`=116351;
UPDATE `creature_template` SET `questItem2`=116351 WHERE `entry` IN (72833,72752,73490,73698) AND `questItem2`=0;
UPDATE `creature_template` SET `questItem2`=0 WHERE `entry`=72162 AND `questItem2`=116351;
