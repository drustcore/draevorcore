-- Plant Pruning (33689, Horde): could not be turned in with 12/12 Dionor defenders.
-- SpecialFlags 2 (QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) makes the quest wait for an area trigger or script event
-- on top of its objectives; nothing sends one here (no area trigger, script or spell), so it never became complete.
-- The Alliance version (36436) has 0. Characters that already have 12/12 complete it when they talk to Rakthoth (QuestHandler checks
-- CanCompleteQuest on the turn-in click since 2026-09-30).
-- Rollback: 2026_09_30_19_world_plant_pruning_turn_in_rollback.sql
UPDATE `quest_template` SET `SpecialFlags`=`SpecialFlags` & ~2 WHERE `Id`=33689 AND `SpecialFlags` & 2;
