-- Tanaan bulk fix proposal proposal_0001 - STATUS: PENDING, NOT APPLIED
-- Category: creature_duplicate_spawn
-- entry 81990 on map 1265: 8 spawn rows (guids 1384954, 1455698, 10123211, 10123381, 10123551, 10123721, 10123891, 10124061) within 1.0 units of each other (max spread 0.00) - likely duplicate spawns
-- Evidence: 8 creature rows for entry 81990 on map 1265 are mutually within 1.0 units - the same class of issue as the Cost of War Khadgar/Thrall/Cordana/Maraad duplication already fixed in this repo's commit history. Likely rather than verified: closely-clustered spawns of the same entry can be intentional (e.g. a tight formation), so this needs a human to confirm before any row is removed. If confirmed, the proposed fix keeps the lowest guid (1384954) and removes the rest (1455698, 10123211, 10123381, 10123551, 10123721, 10123891, 10124061).
--
-- This file is a PROPOSAL ONLY. It has not been run against any
-- database by this tool. A GM must read the evidence above, confirm
-- guid(s) 1455698, 10123211, 10123381, 10123551, 10123721, 10123891, 10124061 are genuinely extra/duplicate
-- spawns of guid 1384954 (not intentional close-together placements,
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
DELETE FROM `creature` WHERE `guid` = 1455698;
DELETE FROM `creature` WHERE `guid` = 10123211;
DELETE FROM `creature` WHERE `guid` = 10123381;
DELETE FROM `creature` WHERE `guid` = 10123551;
DELETE FROM `creature` WHERE `guid` = 10123721;
DELETE FROM `creature` WHERE `guid` = 10123891;
DELETE FROM `creature` WHERE `guid` = 10124061;
-- COMMIT;  -- uncomment only after manual review
ROLLBACK;   -- default to NOT applying anything if run as-is
