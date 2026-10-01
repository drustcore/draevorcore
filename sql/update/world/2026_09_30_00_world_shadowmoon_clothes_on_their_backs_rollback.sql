DELETE FROM `creature` WHERE `guid` BETWEEN 90040400 AND 90040463;

UPDATE `creature` SET `spawntimesecs`=300 WHERE `guid` IN (1430624,1432790,1432795,1432796,1432797,1432799,1432800,1432803,1432804,1432805,1432808,1437713,1437717,1437719,1437722,1437723,1437725,1437726,1438093,1438097,1438099,10616119,10616120,10616121,10616122,10616123,10616124,10616125,10616126,10616127,10616128,10616129);

UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-26 WHERE `entry`=74373 AND `item`=115013;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-20.2394 WHERE `entry`=74374 AND `item`=115013;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-27 WHERE `entry` IN (80220,80787) AND `item`=115013;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-28 WHERE `entry`=80788 AND `item`=115013;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-17 WHERE `entry`=82111 AND `item`=115013;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-18 WHERE `entry`=82112 AND `item`=115013;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-19 WHERE `entry`=82275 AND `item`=115013;
