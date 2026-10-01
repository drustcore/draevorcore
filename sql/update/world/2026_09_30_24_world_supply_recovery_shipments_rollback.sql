-- Rollback of 2026_09_30_24_world_supply_recovery_shipments.sql
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (80323,80957) AND `SourceEntry`=186635 AND `ElseGroup`=1;
UPDATE `creature_template` SET `KillCredit1`=0 WHERE (`entry`=80323 AND `KillCredit1`=80957) OR (`entry`=80957 AND `KillCredit1`=80323);
