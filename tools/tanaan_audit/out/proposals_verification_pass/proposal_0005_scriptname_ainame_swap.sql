-- Tanaan bulk fix proposal 0005 - STATUS: WITHDRAWN - DO NOT APPLY
-- WITHDRAWN 2026-09-23: this proposal's premise was WRONG, caught before
-- execution by re-checking the affected rows with an explicit named-column
-- query (`SELECT entry, AIName, ScriptName ... \G`) right before applying.
-- That check showed ScriptName was ALREADY correctly populated for all six
-- entries below and AIName was already empty - the exact OPPOSITE of what
-- this proposal assumed. The original finding was produced by misreading
-- a raw tab-separated (`mysql -N`, no column headers) query result and
-- misaligning which tab-separated field was which column - a real
-- analysis error, not a database change. APPLYING THIS PROPOSAL WOULD
-- HAVE BROKEN SIX CURRENTLY-CORRECT ROWS by moving a working ScriptName
-- into the unused AIName column and leaving ScriptName empty. It was
-- caught and never executed. Kept in this repo, unexecuted, for an honest
-- record of the mistake - see docs/TANAAN_AUDIT_VERIFICATION.md for the
-- correction. The six entries' real, still-valid problem is that none of
-- them have any spawn anywhere in the database (creature_spawn findings
-- #16,18,19,21,22,23 in the original audit) - unaffected by this error.
--
-- Category: creature_scriptname_ainame_swap (found during manual verification pass, not in the original 38 audit findings)
--
-- EVIDENCE (fully independently verified this session, not guessed):
--
-- 1. src/server/game/AI/CreatureAISelector.cpp, FactorySelector::selectAI():
--    - Line 31: `sScriptMgr->GetCreatureAI(creature)` is checked FIRST. This
--      resolves via creature->GetScriptId(), which is loaded from
--      creature_template.ScriptName (ObjectMgr::GetScriptId). If a script
--      is found this way, the function returns immediately - AIName is
--      NEVER consulted.
--    - Line 34-37: AIName is only checked afterwards, and ONLY against the
--      built-in CreatureAIRegistry (native factory types like "SmartAI",
--      "GuardAI", "TotemAI", "CritterAI", "NullCreatureAI" etc.) - it is
--      NOT a second lookup path into the custom CreatureScript registry.
--
-- 2. For each entry below, creature_template.ScriptName is EMPTY and
--    creature_template.AIName instead holds a string that exactly matches
--    a real, registered CreatureScript class in
--    src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.cpp - confirmed
--    by grepping the file for `CreatureScript("<name>")` constructor calls
--    AND confirming `new <ClassName>();` appears in AddSC_tanaan_jungle()
--    (so the script IS registered engine-side; only the DB column pointing
--    at it is wrong):
--
--      entry   AIName (current, wrong column)      registered class (verified via CreatureScript("...") + new ...() in AddSC_tanaan_jungle)
--      42874   npc_generic_tanaan_guardian          npc_generic_tanaan_guardian (tanaan_jungle.cpp:1921, registered :5802)
--      78883   npc_iron_grunt                       npc_iron_grunt              (tanaan_jungle.cpp:2407, registered :5803)
--      80244   npc_tanaan_khadgar_bridge            npc_tanaan_khadgar_bridge   (tanaan_jungle.cpp:3235, registered :5813)
--      86690   npc_tanaan_gogluk_adds               npc_tanaan_gogluk_adds      (tanaan_jungle.cpp:4718, registered :5831)
--      86691   npc_tanaan_gogluk_adds               npc_tanaan_gogluk_adds      (tanaan_jungle.cpp:4718, registered :5831)
--      300005  npc_black_rock_trigger               npc_black_rock_trigger      (tanaan_jungle.cpp:4955, registered :5833)
--
-- CONCLUSION: as configured today, even for the entries above that DO have
-- a spawn (this proposal doesn't address entries with zero spawns at all -
-- see NO_SAFE_AUTOMATED_FIX.md and the verification report for those),
-- FactorySelector::selectAI() would never select the intended custom AI:
-- ScriptName is empty (fails step 1), and the AIName string is not a
-- registered built-in factory name (fails step 2 too) - the creature would
-- silently fall through to a generic flag/permit-based AI instead.
--
-- PROPOSED FIX: move the string from AIName into ScriptName (the column
-- the engine actually uses for custom scripts), and clear AIName. No new
-- value is invented - both the old and new values already exist verbatim
-- in the current row.
--
-- This file is a PROPOSAL ONLY - not executed by any tool. A GM must
-- review this evidence, take a backup, and manually change ROLLBACK to
-- COMMIT below after review.
--
-- Rollback after applying: restore AIName='<old value>', ScriptName=''
-- for each guid from a pre-change backup (the six UPDATEs below are their
-- own exact inverses, so rollback is simply re-running the swap the other
-- way - no external backup strictly required for THIS specific change,
-- unlike the duplicate-spawn proposals).

START TRANSACTION;

UPDATE `creature_template` SET `ScriptName` = 'npc_generic_tanaan_guardian', `AIName` = '' WHERE `entry` = 42874;
UPDATE `creature_template` SET `ScriptName` = 'npc_iron_grunt',              `AIName` = '' WHERE `entry` = 78883;
UPDATE `creature_template` SET `ScriptName` = 'npc_tanaan_khadgar_bridge',   `AIName` = '' WHERE `entry` = 80244;
UPDATE `creature_template` SET `ScriptName` = 'npc_tanaan_gogluk_adds',      `AIName` = '' WHERE `entry` = 86690;
UPDATE `creature_template` SET `ScriptName` = 'npc_tanaan_gogluk_adds',      `AIName` = '' WHERE `entry` = 86691;
UPDATE `creature_template` SET `ScriptName` = 'npc_black_rock_trigger',     `AIName` = '' WHERE `entry` = 300005;

-- COMMIT;  -- uncomment only after manual review
ROLLBACK;   -- default to NOT applying anything if run as-is
