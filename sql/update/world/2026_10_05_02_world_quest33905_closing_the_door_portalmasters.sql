--
-- Quest 33905 "Closing the Door" - only one Void Portal could be closed.
--
-- Objective: kill Shadowmoon Portalmaster (creature 80181) x3 ("Void Portals
-- closed"). There are 7 "Void Portal" gameobjects (231892) in Shadowmoon Valley
-- (map 1116), but only ONE Portalmaster was spawned - and at x1153 y-987 z-80,
-- nowhere near the portals. Players could find at most one target, so the
-- 3-kill objective was uncompletable.
--
-- Fix: spawn a Shadowmoon Portalmaster at each of the 7 Void Portal locations
-- by cloning the existing working spawn (guid 10642798) row-for-row (so every
-- column - model, equipment, flags, masks, SmartAI - is preserved) and only
-- overriding guid + position. zoneId/areaId set to 0 so the core recomputes
-- them from the new coordinates on load. The original stray spawn is left
-- untouched. Idempotent via the DELETE below.
--

DELETE FROM `creature` WHERE `guid` BETWEEN 910000100 AND 910000106;

CREATE TEMPORARY TABLE `tmp_pm` SELECT * FROM `creature` WHERE `guid` = 10642798;
UPDATE `tmp_pm` SET `zoneId` = 0, `areaId` = 0, `orientation` = 0;

-- Portal 1
UPDATE `tmp_pm` SET `guid` = 910000100, `position_x` = 2442.30, `position_y` = 6353.40, `position_z` = 47.8879;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
-- Portal 2
UPDATE `tmp_pm` SET `guid` = 910000101, `position_x` = 2347.88, `position_y` = 6319.40, `position_z` = 51.7869;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
-- Portal 3
UPDATE `tmp_pm` SET `guid` = 910000102, `position_x` = 2257.21, `position_y` = 6409.49, `position_z` = 43.2287;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
-- Portal 4
UPDATE `tmp_pm` SET `guid` = 910000103, `position_x` = 2277.75, `position_y` = 6518.73, `position_z` = 26.2231;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
-- Portal 5
UPDATE `tmp_pm` SET `guid` = 910000104, `position_x` = 2259.18, `position_y` = 6317.84, `position_z` = 51.7892;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
-- Portal 6
UPDATE `tmp_pm` SET `guid` = 910000105, `position_x` = 2354.00, `position_y` = 6239.96, `position_z` = 59.7603;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
-- Portal 7
UPDATE `tmp_pm` SET `guid` = 910000106, `position_x` = 2198.58, `position_y` = 6462.10, `position_z` = 38.5609;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;

DROP TEMPORARY TABLE `tmp_pm`;
