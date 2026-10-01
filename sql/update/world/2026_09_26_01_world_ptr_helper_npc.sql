-- PTR Helper (190001): personal helper NPC summoned with the .ptr command (see PTRHelper.cpp).
-- Cloned from Blingtron 4000 (43929) for a ready-made friendly model, then turned into a plain gossip NPC.
DELETE FROM `creature_template` WHERE `entry` = 190001;

CREATE TEMPORARY TABLE `tmp_ptr_helper` SELECT * FROM `creature_template` WHERE `entry` = 43929;
UPDATE `tmp_ptr_helper` SET
    `entry`      = 190001,
    `name`       = 'PTR Helper',
    `subname`    = 'Draevor Project',
    `minlevel`   = 100,
    `maxlevel`   = 100,
    `faction`    = 35,
    `npcflag`    = 1,
    `unit_flags` = 0x302, -- non attackable, immune to PC/NPC
    `AIName`     = '',
    `ScriptName` = 'npc_ptr_helper';
INSERT INTO `creature_template` SELECT * FROM `tmp_ptr_helper`;
DROP TEMPORARY TABLE `tmp_ptr_helper`;
