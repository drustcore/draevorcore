-- Supply Recovery (34860 Horde / 34977 Alliance): "Iron Horde Shipments Obtained" x6.
-- Each of the 7 shipment spots has two creatures on top of each other: 80323 (Horde credit, click only with 34860)
-- and 80957 (Alliance credit, click only with 34977). The reference keeps them apart with faction phases (4233 /
-- 4232), which this core does not have, so a click often hits the other faction's copy and does nothing.
-- Both copies now accept either quest, and destroying either one credits both entries.
-- Rollback: 2026_09_30_24_world_supply_recovery_shipments_rollback.sql
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (80323,80957) AND `SourceEntry`=186635 AND `ElseGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,80323,186635,0,1,9,0,34977,0,0,0,0,'','Iron Horde Shipment (Horde copy) - also clickable on Supply Recovery (Alliance)'),
(18,80957,186635,0,1,9,0,34860,0,0,0,0,'','Iron Horde Shipment (Alliance copy) - also clickable on Supply Recovery (Horde)');
UPDATE `creature_template` SET `KillCredit1`=80957 WHERE `entry`=80323 AND `KillCredit1`=0;
UPDATE `creature_template` SET `KillCredit1`=80323 WHERE `entry`=80957 AND `KillCredit1`=0;
