--
-- Quest 36311 "Father and Son" - follow-up to 2026_10_05_01.
--
-- The objective targeted Duna entry 85114, but the Duna actually spawned at the
-- quest location (Arbor Glen tent) is entry 85083 (confirmed in-game via
-- .npc info). 85083 is a pure questgiver (npcflag=2) with no quest to offer, so
-- clicking it did nothing and the 85114 objective never credited.
--
-- Fix: point the interact objective at the Duna that is really there (85083)
-- and give 85083 the gossip flag so clicking it opens a gossip hello, which
-- fires TalkedToCreature(85083) -> satisfies the Type=3 objective.
--

-- Repoint the objective to the spawned Duna (keep Type=3 interact).
UPDATE `quest_template_objective`
   SET `ObjectID` = 85083
 WHERE `QuestID` = 36311 AND `ObjectID` = 85114;

-- Make 85083 clickable: add UNIT_NPC_FLAG_GOSSIP (1) to its existing questgiver flag.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 85083;
