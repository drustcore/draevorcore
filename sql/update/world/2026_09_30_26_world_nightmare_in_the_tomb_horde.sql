-- Nightmare in the Tomb: Horde characters were given the Alliance version.
-- 33529 is the Horde version (Horde races, same objectives), 33530 the Alliance one (Yuuri, Exarch Maladaar). Here
-- The Power Shards (33908, Horde) led on to 33530, and 33529 had no quest giver and only an unspawned ender, so every
-- Horde character got 33530. Now:
--  * The Power Shards leads to 33529; Soulbinder Nyami (75029, its turn-in) also offers 33529 after it.
--  * Lady Liadrin (75121, Horde, the one standing at the tomb) accepts 33529.
--  * 33530 is Alliance-only. Horde characters that already have it can still finish it and turn it in to Liadrin.
--  * Tagar Spinebreaker's ritual credit (2026_09_30_11) also works for 33529.
-- Rollback: 2026_09_30_26_world_nightmare_in_the_tomb_horde_rollback.sql
UPDATE `quest_template` SET `NextQuestIdChain`=33529 WHERE `Id`=33908 AND `NextQuestIdChain`=33530;
UPDATE `quest_template` SET `RequiredRaces`=18875469 WHERE `Id`=33530 AND `RequiredRaces`=0;
UPDATE `quest_template` SET `PrevQuestId`=33908 WHERE `Id`=33529 AND `PrevQuestId`=0;
DELETE FROM `creature_queststarter` WHERE `id`=75029 AND `quest`=33529;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (75029,33529);
DELETE FROM `creature_questender` WHERE `id`=75121 AND `quest`=33529;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (75121,33529);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=3 AND `SourceEntry`=76745 AND `SourceId`=0 AND `ElseGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,3,76745,0,1,9,0,33529,0,0,0,0,'','Tagar - ritual scene - while the Horde quest is taken'),
(22,3,76745,0,1,28,0,33529,0,0,1,0,'','Tagar - ritual scene - until the Horde quest is complete');
