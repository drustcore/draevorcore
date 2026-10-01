-- Rollback of 2026_09_30_07_world_friend_of_the_exarchs_naielle_gossip.sql
DELETE FROM `creature` WHERE `guid`=90040466;
UPDATE `creature` SET `npcflag` = `npcflag` & ~1
 WHERE `guid` IN (70159,188602,188603,189109,189190,198102,212081,251925,266028,1431316,1431560,10546112,10616130);
