-- Rollback of 2026_09_30_26_world_nightmare_in_the_tomb_horde.sql
UPDATE `quest_template` SET `NextQuestIdChain`=33530 WHERE `Id`=33908 AND `NextQuestIdChain`=33529;
UPDATE `quest_template` SET `RequiredRaces`=0 WHERE `Id`=33530 AND `RequiredRaces`=18875469;
UPDATE `quest_template` SET `PrevQuestId`=0 WHERE `Id`=33529 AND `PrevQuestId`=33908;
DELETE FROM `creature_queststarter` WHERE `id`=75029 AND `quest`=33529;
DELETE FROM `creature_questender` WHERE `id`=75121 AND `quest`=33529;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=3 AND `SourceEntry`=76745 AND `SourceId`=0 AND `ElseGroup`=1;
