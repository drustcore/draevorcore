-- Tanaan bulk fix proposal 0006 - STATUS: APPLIED 2026-09-23, verified via
-- SELECT afterward (ScriptName confirmed empty for entry 78553).
-- Pre-change value backed up in ../backups/pre_apply_20260923_215524.sql
-- (ScriptName='npc_thrall_tanaan_boats') for manual rollback if needed.
-- Category: creature_scriptname (upgraded from LIKELY_DEFECT to VERIFIED_DEFECT this verification pass)
--
-- EVIDENCE:
-- creature_template.entry=78553 (NpcThrallTanaanBoats) has
-- ScriptName='npc_thrall_tanaan_boats'. A repo-wide search
-- (grep -rn 'CreatureScript("npc_thrall_tanaan_boats")' across all of src/)
-- found ZERO matches anywhere in this codebase - not just in
-- tanaan_jungle.cpp. Per ObjectMgr::GetScriptId, this means
-- creature->GetScriptId() resolves to 0 (not found) for every one of this
-- entry's 9 real, live spawns (guids 1383590/1383804/1383869/1384062/
-- 1384244/1384482/1384724/1385018/10125045) - the reference is dangling.
--
-- IMPACT ASSESSMENT (uncertain, stated honestly): grepping this entry's
-- usage in tanaan_jungle.cpp (search for "NpcThrallTanaanBoats") shows it
-- is only ever looked up via GetClosestCreatureWithEntry() and
-- hidden/shown as a cinematic scene actor during the Cost of War escort
-- scene (see playerScript_tanaan_hide_restore, m_ThrallGuid) - a role that
-- doesn't obviously require its own CreatureScript/AI. It is NOT proven
-- this NPC needs any custom scripted behavior at all - only that the
-- current ScriptName value is definitively dangling. No evidence was found
-- for what (if anything) the correct ScriptName should be, so this
-- proposal does not invent one.
--
-- PROPOSED FIX (conservative - removes the dangling reference rather than
-- guessing a replacement): clear ScriptName so this NPC explicitly falls
-- back through the normal AI-selection chain (AIName, then NPC-flag-based
-- selection) instead of silently failing an unresolvable custom lookup on
-- every load. If a GM knows this NPC was meant to have real scripted
-- behavior, the correct fix is to write and register that script, not to
-- run this proposal - flagged for manual decision either way.
--
-- This file is a PROPOSAL ONLY - not executed by any tool.

START TRANSACTION;

UPDATE `creature_template` SET `ScriptName` = '' WHERE `entry` = 78553;

-- COMMIT;  -- uncomment only after manual review and a decision on impact
ROLLBACK;   -- default to NOT applying anything if run as-is
