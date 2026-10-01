-- Tanaan bulk fix proposal 0007 - STATUS: APPLIED 2026-09-23, verified via
-- SELECT afterward (35241 -> 18875469, 35242 -> 33555378, confirmed).
-- Pre-change values backed up in ../backups/pre_apply_20260923_215524.sql
-- (35241 was 33555378, 35242 was 18875469) for manual rollback if needed.
-- Category: quest_faction_requirement (upgraded from UNRESOLVED to VERIFIED_DEFECT this verification pass)
--
-- EVIDENCE (fully independently verified, race bitmasks decoded bit-by-bit
-- against standard WoW race IDs, not assumed):
--
-- quest_template.RequiredRaces is the ACTUAL faction-gating mechanism for
-- this quest chain (RequiredTeam is -1/unrestricted on all 13 Horde/
-- Alliance-paired Tanaan quests - that field is a red herring, not a bug,
-- since RequiredRaces already does the job). Decoded bitmasks:
--   33555378 = Orc+Undead+Tauren+Troll+Goblin+BloodElf+PandarenHorde   = full HORDE race set
--   18875469 = Human+Dwarf+NightElf+Gnome+Draenei+Worgen+PandarenAlliance = full ALLIANCE race set
--
-- Checked against all 13 Horde/Alliance-named quests in this chain: 11 of
-- 13 correctly use the matching mask for their name
-- (QuestXxxHorde -> 33555378, QuestXxxAlly -> 18875469). Exactly one pair
-- does not:
--
--   Id=35241  quest_template.Title='Vengeance for the Fallen'
--             enum name: TanaanQuests::QuestVengeanceForTheFallenAlly (tanaan_jungle.h)
--             RequiredRaces = 33555378 (HORDE mask - WRONG for an "Ally" quest)
--   Id=35242  quest_template.Title='Vengeance for the Fallen'
--             enum name: TanaanQuests::QuestVengeanceForTheFallenHorde (tanaan_jungle.h)
--             RequiredRaces = 18875469 (ALLIANCE mask - WRONG for a "Horde" quest)
--
-- This is not just an enum-naming assumption - independently cross-checked
-- two more ways:
--   1. creature_queststarter: 35241 starts at creature entry 81761,
--      35242 starts at creature entry 81763.
--   2. tanaan_jungle.cpp source comments explicitly identify these two
--      starters by faction: "/// 81761 - Ashka, Vengeance for the Fallen
--      (Ally) quest giver" (line ~5750) and "/// 81763 - Rephuura,
--      Vengeance for the Fallen (Horde) quest giver" (line ~5773).
-- Both independent sources agree 35241=Alliance, 35242=Horde - opposite of
-- what RequiredRaces currently enforces. The two correct replacement
-- values (33555378, 18875469) are not invented - both already exist
-- verbatim, used correctly, on the other 11 quests in this exact table.
--
-- RELATED, NOT INCLUDED IN THIS PROPOSAL: quest_template.ExclusiveGroup
-- for Id=35241 is -35241, which is ALSO shared by Id=34421 ('Bled Dry',
-- Horde, unrelated quest name/content). Every other ExclusiveGroup
-- cross-reference in this chain links two narratively-related quests of
-- the SAME faction (verified: 34737<->34739 both 'The Shadowmoon Clan'/
-- Horde, 34431<->34432 both 'The Shadowmoon Clan'/Alliance) - this one
-- links two unrelated quest names of what the evidence above says are
-- OPPOSITE factions, suggesting the same row may have been cloned with a
-- stale ExclusiveGroup value alongside the RequiredRaces error. NOT fixed
-- here: unlike RequiredRaces, no verified-correct replacement value for
-- ExclusiveGroup was established this session - flagged for manual GM
-- review, see the verification report.
--
-- This file is a PROPOSAL ONLY - not executed by any tool.

START TRANSACTION;

UPDATE `quest_template` SET `RequiredRaces` = 18875469 WHERE `Id` = 35241; -- Vengeance for the Fallen (Ally) -> Alliance mask
UPDATE `quest_template` SET `RequiredRaces` = 33555378 WHERE `Id` = 35242; -- Vengeance for the Fallen (Horde) -> Horde mask

-- COMMIT;  -- uncomment only after manual review
ROLLBACK;   -- default to NOT applying anything if run as-is
