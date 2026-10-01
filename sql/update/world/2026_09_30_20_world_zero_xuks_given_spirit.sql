-- Zero Xuks Given (35247): the turn-in, Spirit of Bony Xuk (85980, spawn 1444511), could not be clicked.
-- 2026_09_30_09 turned this spawn from the clickable spirit (86156) into the quest-ender spirit, but the spawn kept
-- 86156's spawn-level unit_flags UNIT_FLAG_NOT_SELECTABLE (0x02000000), which overrides the template.
-- Order in game: talk to Bony Xuk (84748, the living one next to the spirit), choose to watch him commune
-- (scene + "Speak to Bony Xuk" credit), then turn the quest in to the spirit.
-- Rollback: 2026_09_30_20_world_zero_xuks_given_spirit_rollback.sql
UPDATE `creature` SET `unit_flags`=0 WHERE `guid`=1444511 AND `id`=85980 AND `unit_flags`=33554432;
