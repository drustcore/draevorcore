--
-- Quest 33905 "Closing the Door" - correction to 2026_10_05_02.
--
-- The first attempt cloned the Portalmaster onto the 7 "Void Portal" gameobjects
-- (231892), but those sit at x~2200 y~6350 - a different part of Shadowmoon,
-- NOT the quest area. The quest's POI polygon (quest_poi_points, blob id 2) is
-- in Arbor Glen, roughly x985..1238 / y-916..-1276, where the ORIGINAL
-- Portalmaster spawn (guid 10642798 @ 1153,-987) already sits correctly.
--
-- Fix: remove the 7 mis-placed spawns and add 3 Portalmasters inside the quest
-- polygon (coordinates taken from real ground-object placements there, so Z is
-- valid), giving 4 killable targets (original + 3) for the 3-kill objective.
--

-- Remove the mis-placed spawns from 2026_10_05_02.
DELETE FROM `creature` WHERE `guid` BETWEEN 910000100 AND 910000106;

-- Add 3 Portalmasters inside the Arbor Glen quest polygon (clone the working
-- original so model/flags/masks/SmartAI and the correct zone/area are kept).
CREATE TEMPORARY TABLE `tmp_pm` SELECT * FROM `creature` WHERE `guid` = 10642798;

UPDATE `tmp_pm` SET `guid` = 910000100, `position_x` = 1203.37, `position_y` = -1011.45, `position_z` = -75.99, `orientation` = 0;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
UPDATE `tmp_pm` SET `guid` = 910000101, `position_x` = 1146.33, `position_y` = -1131.92, `position_z` = -67.58;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;
UPDATE `tmp_pm` SET `guid` = 910000102, `position_x` = 1218.32, `position_y` = -947.12, `position_z` = -71.50;
INSERT INTO `creature` SELECT * FROM `tmp_pm`;

DROP TEMPORARY TABLE `tmp_pm`;
