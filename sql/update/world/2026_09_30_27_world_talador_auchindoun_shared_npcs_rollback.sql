-- Rollback of 2026_09_30_27_world_talador_auchindoun_shared_npcs.sql
UPDATE `creature_template` SET `faction`=534 WHERE `entry` IN (75392,77582,79434) AND `faction`=35;
UPDATE `quest_template` SET `PrevQuestId`=0 WHERE `Id` IN (34154,34564) AND `PrevQuestId`=34157;
