-- Rollback for 2026_09_29_03_world_shadowmoon_othaar_gossip_reveal.sql

START TRANSACTION;

DELETE FROM `smart_scripts` WHERE `entryorguid`=80076 AND `source_type`=0 AND `id`=6;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=7 AND `SourceEntry`=80076 AND `SourceId`=0;

COMMIT;
