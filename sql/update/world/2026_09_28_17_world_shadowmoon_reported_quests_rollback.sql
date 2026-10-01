-- Shadowmoon Valley reported quests - rollback.
--
-- Removes exactly the rows this change added. The pre-existing live rows on
-- 80642, 80250, 80251 and 76295 were never deleted, so nothing has to be
-- re-imported for them; the *_before.sql dumps are there as a safety net.

START TRANSACTION;

DELETE FROM `smart_scripts` WHERE `entryorguid`=76295 AND `source_type`=0 AND `id`=1;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80250 AND `source_type`=0 AND `id`=3;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80251 AND `source_type`=0 AND `id`=4;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80642 AND `source_type`=0 AND `id`=7;
DELETE FROM `smart_scripts` WHERE `entryorguid`=80642 AND `source_type`=0 AND `id`=8;
DELETE FROM `smart_scripts` WHERE `entryorguid`=231017 AND `source_type`=0 AND `id`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8007300 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897200 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897201 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897202 AND `source_type`=9;
DELETE FROM `smart_scripts` WHERE `entryorguid`=8897203 AND `source_type`=9;
DELETE FROM `creature_template` WHERE `entry`=231017;

COMMIT;
