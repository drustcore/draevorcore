-- The Sacking of the Saberon (33660): no turn-in marker and the nearby Rakthoth did not take it.
-- Its turn-in areas on the map (blobs 0-3) depend on PlayerConditions (31268-31271) this core does not evaluate, so
-- none showed, and only the Rakthoth at the saberon camp (82225, 6768,744) ended it. The Rakthoths at the other two
-- turn-in spots (82222: 6787,904 and 6920,791) now accept it too, and the camp turn-in area shows unconditionally.
-- Rollback: 2026_09_30_28_world_sacking_of_the_saberon_turn_in_rollback.sql
DELETE FROM `creature_questender` WHERE `id`=82222 AND `quest`=33660;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (82222,33660);
UPDATE `quest_poi` SET `PlayerConditionID`=0 WHERE `QuestID`=33660 AND `BlobIndex`=2 AND `PlayerConditionID`=31269;
