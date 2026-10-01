-- Shadowmoon Valley - The Traitor's True Name (34792): the transformation never came.
--
-- Player report: Othaar unmasks and fights, says "I have taken my new name...", but
-- Socrethar never appears and 'Deal with the Traitor' stays 0/1.
--
-- Othaar's row 3 is SMART_EVENT_HEALT_PCT 0-2% with repeat 0/0. In this core that
-- event re-arms itself with RecalcTimer(0,0) and fires again on the next update
-- (SmartScript.cpp, case SMART_EVENT_HEALT_PCT), and Othaar cannot drop below 1%
-- (Set Invincibility HP on respawn). So every update called action list 8007602
-- again, SetScript9 restarted it from row 0, and row 5 - the 8 s delayed cast of
-- 166672 Socrethar Transform, which summons Socrethar - was never reached.
-- Socrethar's own 2% rows (list 8262500 and the threat-list credit) have the same
-- shape. All three become SMART_EVENT_FLAG_NOT_REPEATABLE, which is cleared again
-- when the creature resets or respawns (SmartScript::OnReset).
-- --------------------------------------------------------------------------

START TRANSACTION;

UPDATE `smart_scripts` SET `event_flags`=`event_flags`|1
  WHERE `source_type`=0 AND ((`entryorguid`=80076 AND `id`=3) OR (`entryorguid`=82625 AND `id` IN (2,7))) AND `event_type`=2;

COMMIT;
