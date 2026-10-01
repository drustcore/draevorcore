-- Tanaan bulk fix proposal proposal_0004 - STATUS: PENDING, NOT APPLIED
-- Category: creature_duplicate_spawn
-- entry 82057 on map 1265: 2 spawn rows (guids 610111997, 610112001) within 1.0 units of each other (max spread 0.00) - likely duplicate spawns
-- Evidence: 2 creature rows for entry 82057 on map 1265 are mutually within 1.0 units - the same class of issue as the Cost of War Khadgar/Thrall/Cordana/Maraad duplication already fixed in this repo's commit history. Likely rather than verified: closely-clustered spawns of the same entry can be intentional (e.g. a tight formation), so this needs a human to confirm before any row is removed. If confirmed, the proposed fix keeps the lowest guid (610111997) and removes the rest (610112001).
--
-- This file is a PROPOSAL ONLY. It has not been run against any
-- database by this tool. A GM must read the evidence above, confirm
-- guid(s) 610112001 are genuinely extra/duplicate
-- spawns of guid 610111997 (not intentional close-together placements,
-- e.g. a formation), take a backup, and then run the DELETE(s) below
-- manually inside a transaction.
--
-- To roll back after applying: re-run the exact original INSERT for
-- each removed guid from your last creature table backup/dump - this
-- proposal does not capture the full row (only guid/entry/map/position,
-- per the audit query), so a real rollback needs a real backup, not
-- this file. Do not attempt to hand-reconstruct a full spawn row from
-- a partial record.

START TRANSACTION;
DELETE FROM `creature` WHERE `guid` = 610112001;
-- COMMIT;  -- uncomment only after manual review
ROLLBACK;   -- default to NOT applying anything if run as-is
