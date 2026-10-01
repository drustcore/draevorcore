-- Shadowmoon Valley - Cooking With Unstable Herbs (33788) set to QUEST_FLAGS_AUTOCOMPLETE (0x00100000) at the user's
-- request, the same design bypass as the other *_autocomplete migrations: Fiona (76204, giver and ender) takes the quest
-- back without the brewing (2026_09_30_01) or Gidwin's objective. The brewing scripts stay in place but are no longer
-- needed to finish the quest.
--
-- Rollback: 2026_09_30_03_world_shadowmoon_cooking_with_unstable_herbs_autocomplete_rollback.sql
UPDATE `quest_template` SET `Flags` = `Flags` | 0x00100000 WHERE `Id` = 33788 AND `Flags` = 37748744;
