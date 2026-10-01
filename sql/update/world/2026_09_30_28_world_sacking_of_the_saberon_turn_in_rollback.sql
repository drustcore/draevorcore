-- Rollback of 2026_09_30_28_world_sacking_of_the_saberon_turn_in.sql
DELETE FROM `creature_questender` WHERE `id`=82222 AND `quest`=33660;
UPDATE `quest_poi` SET `PlayerConditionID`=31269 WHERE `QuestID`=33660 AND `BlobIndex`=2 AND `PlayerConditionID`=0;
