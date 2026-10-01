-- Player bug report (Discord #bug-reports, TigerFist): 36 WoD quests listed with no description. Every one was checked
-- (starter/ender spawns and effective quest flags, objective credit sources, item drop sources, phases, clickability,
-- LegionCore reference). The quests below had a real break and get the retail behaviour back; the rest showed no data
-- break and are listed in tools/quest_reports/vps_batch_2026_09_30/changelog_2026_09_30.md.
--
-- Blasted Lands (map 1190, the Iron Horde invasion copy of zone 4 this DB uses - 2026_09_28_08 put Thrall there too)
--  * Gar'mak Bladetwist (35763): the target 82918 had no spawn anywhere. Spawned at the reference position
--    (LegionCore 11785129: map 0 phase 2 there = map 1190 here), phaseMask 1 like Thrall.
--  * Warning Orgrimmar (36940): the quest_template row did not exist at all (only Thrall's starter row), so Horde
--    players never got it. Imported from the reference: 'Speak with High Overlord Saurfang.', no objectives, 228000
--    copper + Iron Starlette (111660), Horde only; enders Saurfang (14720) and Vol'jin (86832) as in the reference,
--    turn-in POI in Orgrimmar. Cloned from its sibling 35763 (same zone, level, flags) with the differing fields set.
-- Talador
--  * What the Draenei Found (33579): the ender Raksi 75469 had no spawn. Reference spawn (LegionCore 377217).
--  * Creating the Ink (34634, also 34635/34636): the ender Kirin Tor Magus 80193 ('Conjurer Luminrath', summoned by
--    161776 in retail) had no spawn and nothing casts 161776. Spawned at the quests' turn-in POI (3164, 796),
--    navmesh z 78.11 (ground level of the Arcane Guardians / lanterns around it).
--  * Old Friends, New Enemies (35226): Orgrim Doomhammer 81699 and the Grom'kar Lieutenant 81704 were only spawned in
--    phaseMask 2, which nothing in Talador gives (all 6662 phase_definitions rows carry phasemask 0), so objectives
--    'Orgrim confronted' and the Lieutenant could never be done. The Orgrim next to Durotan and the Lieutenant are
--    moved to the normal phase; Orgrim is made non-hostile (retail: he is confronted, not fought - he was a hostile
--    level 97 faction 14 NPC here) and killing the Lieutenant also credits 'Orgrim confronted'.
-- Gorgrond (Horde, Rakthoth's chain)
--  * Ambassador to the Ancient / Plant Pruning (33685/33689), Beatface vs. Boulder / Shredder vs. Saberon
--    (33662/33663), Steamscar "Reagents" / The Sacking of the Saberon (33661/33660): Rakthoth moves along the chain
--    as 85089 -> 82222 -> 82225 and none of those three had a spawn (reference neither, no summon source), so the
--    chain stopped at the first turn-in. Each is spawned at its quests' turn-in POI: 85089 (6973, 873) next to
--    Altauur, 82222 at (6787, 904) and (6920, 791) (33662 and 33663 point at one each), 82225 at (6768, 744).
--  * Zero Xuks Given (35247): the ender Spirit of Bony Xuk 85980 had no spawn; the spirit standing on the turn-in POI
--    is 86156, the pre-quest copy (no quests, nothing references it). That spawn becomes 85980.
-- Frostfire Ridge
--  * Burn Them Down (34073): the Sticky Tarbomb (109164 -> 156101 'Tarbomb Burst', dummy on units around the impact)
--    had nothing reacting to it: the three Incubator Cages had no SmartAI, the West cage even carried the Shadowmoon
--    Burial Grounds 'creature_exhumer' script and a hostile faction. 156101 now only targets the three cages, and a
--    cage hit by it credits its objective (77539 / 77702 / 77703) and burns (despawns, 5 min respawn).
-- Spires of Arak
--  * Baby Bird (34886): 'Gather 8 Ravager Grubs' wants item 111934, which had no item_sparse data (hotfix
--    2026_09_30_00 adds it) and no source: the grubs' spellclick 175534 'Dummy Interact (Looting)' did nothing and the
--    grubs were not clickable (2026_09_30_10). Clicking a grub while on the quest now gives the grub and removes it;
--    respawn 2 h -> 1 min (14 grubs for 8 per player).
--  * Supply Recovery (34860, Talador): the Iron Horde Shipments' spellclick is 186635 'Shadow of Death' (instakill -
--    the reference uses the same), but the NPC was not clickable (2026_09_30_10). Clicking is limited to the quest.
--
-- Rollback: 2026_09_30_09_world_reported_quests_batch2_rollback.sql

DELETE FROM `creature` WHERE `guid` BETWEEN 90040467 AND 90040473;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseID`,`PhaseGroupID`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`currentwaypoint`,`curhealth`,`curmana`,`MovementType`,`npcflag`,`npcflag2`,`unit_flags`,`unit_flags2`,`unit_flags3`,`dynamicflags`,`WorldEffectID`,`isActive`) VALUES
(90040467,82918,1190,4,1437,1,1,0,0,0,0,-10859.2,-2662.9,54.9774,4.83572,120,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040468,75469,1116,6662,6959,1,65535,0,0,0,0,2926.87,905.469,144.143,3.96946,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040469,80193,1116,6662,7157,1,65535,0,0,0,0,3164.0,796.0,78.11,0.29,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040470,85089,1116,6721,7190,1,65535,0,0,0,0,6973.0,873.0,94.07,5.39,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040471,82222,1116,6721,7304,1,65535,0,0,0,0,6787.0,904.0,149.3,3.9,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040472,82222,1116,6721,7304,1,65535,0,0,0,0,6920.0,791.0,156.17,3.9,300,0,0,0,0,0,0,0,0,0,0,0,0,0),
(90040473,82225,1116,6721,7304,1,65535,0,0,0,0,6768.0,744.0,190.32,0.8,300,0,0,0,0,0,0,0,0,0,0,0,0,0);

DELETE FROM `quest_template` WHERE `Id`=36940;
INSERT INTO `quest_template` (`Id`,`Method`,`Level`,`MinLevel`,`MaxLevel`,`PackageID`,`ZoneOrSort`,`Type`,`SuggestedPlayers`,`LimitTime`,`RequiredTeam`,`RequiredClasses`,`RequiredRaces`,`RequiredSkillId`,`RequiredSkillPoints`,`RequiredFactionKills`,`RequiredFactionKillsCount`,`RequiredPetBattleWith`,`RequiredMinRepFaction`,`RequiredMaxRepFaction`,`RequiredMinRepValue`,`RequiredMaxRepValue`,`PrevQuestId`,`NextQuestId`,`ExclusiveGroup`,`NextQuestIdChain`,`RewardXPId`,`RewardXPId2`,`RewardMoney`,`RewardMoneyMaxLevel`,`RewardSpell`,`RewardSpellCast`,`RewardHonor`,`RewardHonorMultiplier`,`RewardMailTemplateId`,`RewardMailDelay`,`SourceItemId`,`SourceSpellId`,`Flags`,`Flags2`,`SpecialFlags`,`MinimapTargetMark`,`RewardTitleId`,`RequiredPlayerKills`,`RewardTalents`,`RewardArenaPoints`,`RewardSkillId`,`RewardSkillPoints`,`RewardReputationMask`,`QuestGiverPortrait`,`QuestTurnInPortrait`,`RewardItemId1`,`RewardItemId2`,`RewardItemId3`,`RewardItemId4`,`RewardItemCount1`,`RewardItemCount2`,`RewardItemCount3`,`RewardItemCount4`,`RewardChoiceItemId1`,`RewardChoiceItemId2`,`RewardChoiceItemId3`,`RewardChoiceItemId4`,`RewardChoiceItemId5`,`RewardChoiceItemId6`,`RewardChoiceItemCount1`,`RewardChoiceItemCount2`,`RewardChoiceItemCount3`,`RewardChoiceItemCount4`,`RewardChoiceItemCount5`,`RewardChoiceItemCount6`,`RewardFactionId1`,`RewardFactionId2`,`RewardFactionId3`,`RewardFactionId4`,`RewardFactionId5`,`RewardFactionValueId1`,`RewardFactionValueId2`,`RewardFactionValueId3`,`RewardFactionValueId4`,`RewardFactionValueId5`,`RewardFactionValueIdOverride1`,`RewardFactionValueIdOverride2`,`RewardFactionValueIdOverride3`,`RewardFactionValueIdOverride4`,`RewardFactionValueIdOverride5`,`PointMapId`,`PointX`,`PointY`,`PointOption`,`Title`,`Objectives`,`Details`,`EndText`,`OfferRewardText`,`RequestItemsText`,`CompletedText`,`RequiredSourceItemId1`,`RequiredSourceItemId2`,`RequiredSourceItemId3`,`RequiredSourceItemId4`,`RequiredSourceItemCount1`,`RequiredSourceItemCount2`,`RequiredSourceItemCount3`,`RequiredSourceItemCount4`,`RewardCurrencyId1`,`RewardCurrencyId2`,`RewardCurrencyId3`,`RewardCurrencyId4`,`RewardCurrencyCount1`,`RewardCurrencyCount2`,`RewardCurrencyCount3`,`RewardCurrencyCount4`,`QuestGiverTextWindow`,`QuestGiverTargetName`,`QuestTurnTextWindow`,`QuestTurnTargetName`,`SoundAccept`,`SoundTurnIn`,`DetailsEmote1`,`DetailsEmote2`,`DetailsEmote3`,`DetailsEmote4`,`DetailsEmoteDelay1`,`DetailsEmoteDelay2`,`DetailsEmoteDelay3`,`DetailsEmoteDelay4`,`EmoteOnIncomplete`,`EmoteOnComplete`,`OfferRewardEmote1`,`OfferRewardEmote2`,`OfferRewardEmote3`,`OfferRewardEmote4`,`OfferRewardEmoteDelay1`,`OfferRewardEmoteDelay2`,`OfferRewardEmoteDelay3`,`OfferRewardEmoteDelay4`,`StartScript`,`CompleteScript`,`BuildVerified`)
SELECT 36940 AS `Id`,`Method`,`Level`,`MinLevel`,`MaxLevel`,`PackageID`,`ZoneOrSort`,`Type`,`SuggestedPlayers`,`LimitTime`,`RequiredTeam`,`RequiredClasses`,33555378 AS `RequiredRaces`,`RequiredSkillId`,`RequiredSkillPoints`,`RequiredFactionKills`,`RequiredFactionKillsCount`,`RequiredPetBattleWith`,`RequiredMinRepFaction`,`RequiredMaxRepFaction`,`RequiredMinRepValue`,`RequiredMaxRepValue`,0 AS `PrevQuestId`,0 AS `NextQuestId`,0 AS `ExclusiveGroup`,0 AS `NextQuestIdChain`,6 AS `RewardXPId`,`RewardXPId2`,228000 AS `RewardMoney`,6 AS `RewardMoneyMaxLevel`,0 AS `RewardSpell`,0 AS `RewardSpellCast`,`RewardHonor`,`RewardHonorMultiplier`,`RewardMailTemplateId`,`RewardMailDelay`,`SourceItemId`,`SourceSpellId`,`Flags`,`Flags2`,`SpecialFlags`,`MinimapTargetMark`,`RewardTitleId`,`RequiredPlayerKills`,`RewardTalents`,`RewardArenaPoints`,`RewardSkillId`,`RewardSkillPoints`,`RewardReputationMask`,31232 AS `QuestGiverPortrait`,0 AS `QuestTurnInPortrait`,111660 AS `RewardItemId1`,`RewardItemId2`,`RewardItemId3`,`RewardItemId4`,1 AS `RewardItemCount1`,`RewardItemCount2`,`RewardItemCount3`,`RewardItemCount4`,`RewardChoiceItemId1`,`RewardChoiceItemId2`,`RewardChoiceItemId3`,`RewardChoiceItemId4`,`RewardChoiceItemId5`,`RewardChoiceItemId6`,`RewardChoiceItemCount1`,`RewardChoiceItemCount2`,`RewardChoiceItemCount3`,`RewardChoiceItemCount4`,`RewardChoiceItemCount5`,`RewardChoiceItemCount6`,`RewardFactionId1`,`RewardFactionId2`,`RewardFactionId3`,`RewardFactionId4`,`RewardFactionId5`,`RewardFactionValueId1`,`RewardFactionValueId2`,`RewardFactionValueId3`,`RewardFactionValueId4`,`RewardFactionValueId5`,`RewardFactionValueIdOverride1`,`RewardFactionValueIdOverride2`,`RewardFactionValueIdOverride3`,`RewardFactionValueIdOverride4`,`RewardFactionValueIdOverride5`,`PointMapId`,`PointX`,`PointY`,`PointOption`,'Warning Orgrimmar' AS `Title`,'Speak with High Overlord Saurfang.' AS `Objectives`,'We have slowed the Iron Horde down, but this war is far from over... I''ll stay here and continue our efforts to hold back the Iron Horde.$b$bThe Warchief needs to know about what we have accomplished here today, and the threat we face in the future.$b$bIt is probably best if you report to High Overlord Saurfang yourself, $c.' AS `Details`,'' AS `EndText`,'This is more trouble than I first tink. Da Iron Horde be strong, but we are da true Horde, and we be stronger.$b$bI fear this is da start of much bloodshed, before we go ta war, we be needin'' a plan.' AS `OfferRewardText`,NULL AS `RequestItemsText`,'' AS `CompletedText`,`RequiredSourceItemId1`,`RequiredSourceItemId2`,`RequiredSourceItemId3`,`RequiredSourceItemId4`,`RequiredSourceItemCount1`,`RequiredSourceItemCount2`,`RequiredSourceItemCount3`,`RequiredSourceItemCount4`,`RewardCurrencyId1`,`RewardCurrencyId2`,`RewardCurrencyId3`,`RewardCurrencyId4`,`RewardCurrencyCount1`,`RewardCurrencyCount2`,`RewardCurrencyCount3`,`RewardCurrencyCount4`,'Military leader of the Horde.' AS `QuestGiverTextWindow`,'High Overlord Saurfang' AS `QuestGiverTargetName`,'' AS `QuestTurnTextWindow`,'' AS `QuestTurnTargetName`,`SoundAccept`,`SoundTurnIn`,`DetailsEmote1`,`DetailsEmote2`,`DetailsEmote3`,`DetailsEmote4`,`DetailsEmoteDelay1`,`DetailsEmoteDelay2`,`DetailsEmoteDelay3`,`DetailsEmoteDelay4`,`EmoteOnIncomplete`,`EmoteOnComplete`,`OfferRewardEmote1`,`OfferRewardEmote2`,`OfferRewardEmote3`,`OfferRewardEmote4`,`OfferRewardEmoteDelay1`,`OfferRewardEmoteDelay2`,`OfferRewardEmoteDelay3`,`OfferRewardEmoteDelay4`,`StartScript`,`CompleteScript`,`BuildVerified`
FROM `quest_template` WHERE `Id`=35763;
DELETE FROM `creature_questender` WHERE `quest`=36940;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (14720,36940),(86832,36940);
DELETE FROM `quest_poi` WHERE `QuestID`=36940;
INSERT INTO `quest_poi` (`QuestID`,`BlobIndex`,`ObjectiveIndex`,`MapID`,`WorldMapAreaId`,`Floor`,`Priority`,`Flags`,`WorldEffectID`,`PlayerConditionID`,`Unk`) VALUES (36940,0,-1,1,321,0,0,0,0,0,950830);
DELETE FROM `quest_poi_points` WHERE `questId`=36940;
INSERT INTO `quest_poi_points` (`questId`,`id`,`idx`,`x`,`y`) VALUES (36940,0,0,1670,-4343);

UPDATE `creature` SET `id`=85980 WHERE `guid`=1444511 AND `id`=86156;

UPDATE `creature` SET `phaseMask`=65535 WHERE `guid` IN (610112832,610112833) AND `phaseMask`=2;
UPDATE `creature_template` SET `faction`=35, `unit_flags`=`unit_flags`|0x300 WHERE `entry`=81699 AND `faction`=14;
DELETE FROM `smart_scripts` WHERE `entryorguid`=81704 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(81704,0,2,0,6,0,100,0,0,0,0,0,33,81699,0,0,0,0,0,7,0,0,0,0,0,0,0,'Grom''kar Lieutenant - On death - Credit ''Orgrim confronted'' (35226)');

UPDATE `creature_template` SET `AIName`='SmartAI', `ScriptName`='' WHERE `entry` IN (77539,77702,77703);
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=77702 AND `faction`=16;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (77539,77702,77703) AND `source_type`=0;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(77539,0,0,1,8,0,100,0,156101,0,0,0,33,77539,0,0,0,0,0,7,0,0,0,0,0,0,0,'North Incubator Cage - On Tarbomb Burst hit - Credit'),
(77539,0,1,0,61,0,100,0,0,0,0,0,41,1000,0,0,0,0,0,1,0,0,0,0,0,0,0,'North Incubator Cage - Link - Burn (despawn, respawns)'),
(77702,0,0,1,8,0,100,0,156101,0,0,0,33,77702,0,0,0,0,0,7,0,0,0,0,0,0,0,'West Incubator Cage - On Tarbomb Burst hit - Credit'),
(77702,0,1,0,61,0,100,0,0,0,0,0,41,1000,0,0,0,0,0,1,0,0,0,0,0,0,0,'West Incubator Cage - Link - Burn (despawn, respawns)'),
(77703,0,0,1,8,0,100,0,156101,0,0,0,33,77703,0,0,0,0,0,7,0,0,0,0,0,0,0,'South Incubator Cage - On Tarbomb Burst hit - Credit'),
(77703,0,1,0,61,0,100,0,0,0,0,0,41,1000,0,0,0,0,0,1,0,0,0,0,0,0,0,'South Incubator Cage - Link - Burn (despawn, respawns)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=156101;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,156101,0,0,31,0,3,77539,0,0,0,'','Tarbomb Burst - Incubator Cage 77539'),
(13,1,156101,0,1,31,0,3,77702,0,0,0,'','Tarbomb Burst - Incubator Cage 77702'),
(13,1,156101,0,2,31,0,3,77703,0,0,0,'','Tarbomb Burst - Incubator Cage 77703');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=80472 AND `AIName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=80472 AND `source_type`=0;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(80472,0,0,1,73,0,100,0,0,0,0,0,56,111934,1,0,0,0,0,7,0,0,0,0,0,0,0,'Ravager Grub - On spellclick - Give Ravager Grub (34886)'),
(80472,0,1,0,61,0,100,0,0,0,0,0,41,500,0,0,0,0,0,1,0,0,0,0,0,0,0,'Ravager Grub - Link - Despawn (respawns)');
UPDATE `creature` SET `spawntimesecs`=60 WHERE `id`=80472 AND `spawntimesecs`=7200;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (80472,80323);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,80472,175534,0,0,9,0,34886,0,0,0,0,'','Ravager Grub - clickable only on Baby Bird'),
(18,80323,186635,0,0,9,0,34860,0,0,0,0,'','Iron Horde Shipment - clickable only on Supply Recovery');
