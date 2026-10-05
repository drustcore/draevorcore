--
-- Quest 34779 "Circle the Wagon" - STOPGAP (content not implemented).
--
-- All three objectives credit internal dummy creatures (81956 "Find Wagon",
-- 81957 "Defend Camp", 81958 "Escort the Laborers" - all "[INTERNAL ONLY]")
-- that have no spawns, no AI and no scripted event chain. The quest's event
-- (locate wagon -> defend camp -> escort laborers) is simply not built, so the
-- quest is uncompletable.
--
-- Until the event is scripted, grant the three credits on accept so players are
-- not blocked. quest_template.StartScript is already 34779, so quest_start_scripts
-- rows keyed by 34779 run when the quest is accepted. SCRIPT_COMMAND_KILL_CREDIT
-- (command 8, datalong = creature entry, datalong2 = 0 personal) satisfies each
-- Type=0 NPC objective. Idempotent via the DELETE below.
--
-- NOTE: this auto-completes the quest; it is a stopgap, not the real content.
--

DELETE FROM `quest_start_scripts`
 WHERE `id` = 34779 AND `command` = 8 AND `datalong` IN (81956, 81957, 81958);

INSERT INTO `quest_start_scripts`
    (`id`, `delay`, `command`, `datalong`, `datalong2`, `dataint`, `x`, `y`, `z`, `o`) VALUES
    (34779, 0, 8, 81956, 0, 0, 0, 0, 0, 0),
    (34779, 1, 8, 81957, 0, 0, 0, 0, 0, 0),
    (34779, 2, 8, 81958, 0, 0, 0, 0, 0, 0);
