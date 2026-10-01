-- Rollback of 2026_09_30_14_world_cut_em_out_sootweed.sql
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-60 WHERE `entry` IN (72833,72752,73490,73698) AND `item`=116351;
UPDATE `creature_template` SET `questItem2`=0 WHERE `entry` IN (72833,72752,73490,73698) AND `questItem2`=116351;
UPDATE `creature_template` SET `questItem2`=116351 WHERE `entry`=72162 AND `questItem2`=0;
