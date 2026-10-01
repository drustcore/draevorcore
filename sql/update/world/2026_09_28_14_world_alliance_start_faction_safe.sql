-- Alliance start (Tanaan intro Alliance path, Shadowmoon Valley start, Alliance garrison level 1) - faction-safe fixes.
-- Audit: tools/alliance_audit (alliance_audit.py -> audit_result.txt), report tools/alliance_audit/fix_2026_09_28/FIX_REPORT.md.
-- Every change below touches only Alliance-only quests/NPCs, except #1 (Maladaar, shared Tanaan map, Horde risk LOW).

-- 1. Exarch Maladaar (79537, Tanaan intro): faction 7 is neutral to both factions, so anyone could attack and kill him.
--    He ends A Potential Ally (34478) and Masters of Shadow (34431) and starts Keli'dan the Breaker (34436); killed, he
--    blocks those three Alliance quests until respawn. uwow and world both have faction 35 (friendly to everyone). His
--    "freed" credit comes from the Ring of Fire scene / Iron Horde Gibbet (tanaan_jungle.cpp), never from a kill, and
--    no script sets his faction. Horde: he stays visible (shared story cast), only no longer attackable.
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=79537 AND `faction`=7;

-- 2. Alliance garrison quests had RequiredRaces 0 (every race). Horde has its own IDs for all four (34378 Establish
--    Your Garrison, 34461 Build Your Barracks, 34861 We Need An Army, 34775 Mission Probable) and every code path that
--    grants these (GarrisonNPC.cpp, GarrisonNPC_Alliance.cpp, the Alliance garrison site scripts) is Alliance-side.
--    Same Alliance mask as the other Alliance start quests (18875469). Only Alliance characters have them in the log.
UPDATE `quest_template` SET `RequiredRaces`=18875469 WHERE `Id` IN (34586,34587,34646,34692) AND `RequiredRaces`=0;

-- 3. Ship Salvage / Pale Moonlight / Keeping it Together require Establish Your Garrison (uwow PrevQuestID 34586);
--    live had no prerequisite, so Baros offered them next to the unfinished Establish Your Garrison turn-in.
UPDATE `quest_template` SET `PrevQuestId`=34586 WHERE `Id` IN (35166,35174,35176) AND `PrevQuestId`=0;

-- 4. Qiana Moonshadow (79446) out in Shadowmoon Valley: her gossip-hello SmartAI summons a personal copy and despawns
--    her for 2 minutes. Any player - including a Horde player (faction 2362 is neutral to Horde) or an Alliance player
--    without the quest - could make her vanish for everyone. The event now fires only for characters that have
--    "Qiana Moonshadow" (34646) in their log. The quest credit (talk-to, TalkedToCreature on gossip hello) is unchanged.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=2 AND `SourceEntry`=79446 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,2,79446,0,0,9,0,34646,0,0,0,0,'','Qiana Moonshadow - gossip hello summon/despawn only with Qiana Moonshadow (34646) taken');

-- 5. POI blobs of Alliance-only quests linked to the wrong objective (uwow links blobs by QuestObjectiveID,
--    fallback QuestObjectID; tools/alliance_audit/poi_fix_gen.py): Bled Dry, Masters of Shadow, For the Alliance!,
--    Pale Moonlight, Keeping it Together, Build Your Barracks.
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35240 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34431 AND `BlobIndex`=1 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34431 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=34431 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=34583 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35174 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=35176 AND `BlobIndex`=2 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=35176 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=2 WHERE `QuestID`=34587 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=34587 AND `BlobIndex`=4 AND `ObjectiveIndex`=0;
