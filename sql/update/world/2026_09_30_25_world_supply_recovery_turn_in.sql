-- Supply Recovery (34977, Alliance version) held by Horde characters could not be turned in.
-- Before 2026_09_29 made the Alliance quests Alliance-only, Horde characters could take 34977 from Miall (80628,
-- Alliance faction 534). They can finish it now (2026_09_30_24) but cannot talk to Miall. Morketh Bladehowl (80339,
-- faction 35), who gives and ends the Horde version 26 yd away, now also accepts the Alliance version.
-- Rollback: 2026_09_30_25_world_supply_recovery_turn_in_rollback.sql
DELETE FROM `creature_questender` WHERE `id`=80339 AND `quest`=34977;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (80339,34977);
