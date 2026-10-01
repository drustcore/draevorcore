-- Rollback for 2026_09_28_21_world_shadowmoon_reported_quests_round2.sql
--
-- Only rows this update added are removed, plus the two values it changed are put
-- back exactly as they were: both Volatile Spore templates go back to lootid=0 and
-- both fishing loot rows go back to the disabled -100 that retail shipped.
-- --------------------------------------------------------------------------

START TRANSACTION;

-- 1. quest 34784 - item 113192 'Volatile Spore'
DELETE FROM `creature_loot_template` WHERE `Entry`=82328 AND `Item`=113192;
DELETE FROM `creature_loot_template` WHERE `Entry`=80018 AND `Item`=113192;

UPDATE `creature_template` SET `lootid`=0 WHERE `entry`=82328;
UPDATE `creature_template` SET `lootid`=0 WHERE `entry`=80018;

-- 2. quests 36131 / 36201 - fishing loot and the two added pools
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=-100 WHERE `Entry`=6720 AND `Item`=114625;
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=-100 WHERE `Entry`=6719 AND `Item`=114876;

DELETE FROM `gameobject` WHERE `guid` IN (910000424,910000425);
DELETE FROM `gameobject_template` WHERE `entry` IN (230902,230903);

-- 3. quest 35556 - the two added starters
DELETE FROM `creature` WHERE `guid`=910000004;
DELETE FROM `gameobject` WHERE `guid`=910000426;

COMMIT;
