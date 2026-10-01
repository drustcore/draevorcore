-- Frostfire Ridge - Mulverick's Plight (33483): every objective blob was on ObjectiveIndex 0 (the cage),
-- so the key and axe objectives had no map area. uwow links the blobs by QuestObjectiveID
-- (Idx1 = live BlobIndex): 1,2 -> 271427 Mulverick's Axes (Index 3), 3 -> 271425 Turgall's key (Index 1),
-- 4 -> 271961 cage (Index 0, already right). QueryHandler sends GetQuestObjectiveXIndex(ObjectiveIndex).
UPDATE `quest_poi` SET `ObjectiveIndex`=3 WHERE `QuestID`=33483 AND `BlobIndex` IN (1,2) AND `ObjectiveIndex`=0;
UPDATE `quest_poi` SET `ObjectiveIndex`=1 WHERE `QuestID`=33483 AND `BlobIndex`=3 AND `ObjectiveIndex`=0;
