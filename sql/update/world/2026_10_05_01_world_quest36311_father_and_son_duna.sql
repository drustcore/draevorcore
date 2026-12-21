--
-- Quest 36311 "Father and Son" - objective "Duna Found" uncompletable.
--
-- Root cause (verified against engine):
--   * Duna (creature_template entry 85114) had npcflag=0, so she was not
--     clickable -> the player could never interact with her.
--   * The objective was Type=0 (QUEST_OBJECTIVE_TYPE_NPC). In this core a
--     Type=0 NPC objective is only credited by KilledMonsterCredit
--     (Player::QuestObjectiveSatisfy), and a friendly find/talk NPC is never
--     killed. Player::TalkedToCreature (called on gossip hello in
--     NPCHandler.cpp) only satisfies Type=3 (QUEST_OBJECTIVE_TYPE_NPC_INTERACT).
--
-- Fix: make Duna interactable (gossip flag) and turn the objective into an
-- interact objective, so clicking/talking to her satisfies it through the
-- existing TalkedToCreature -> QuestObjectiveSatisfy path.
--

-- 1) Make Duna clickable (UNIT_NPC_FLAG_GOSSIP = 1).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 85114;

-- 2) "Duna Found": Type 0 (NPC kill) -> Type 3 (NPC interact/talk).
UPDATE `quest_template_objective`
   SET `Type` = 3
 WHERE `QuestID` = 36311 AND `ObjectID` = 85114 AND `Type` = 0;
