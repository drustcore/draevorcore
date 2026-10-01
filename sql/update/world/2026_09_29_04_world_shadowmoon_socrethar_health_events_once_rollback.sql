-- Rollback for 2026_09_29_04_world_shadowmoon_socrethar_health_events_once.sql
-- All three rows had event_flags 0 before.

START TRANSACTION;

UPDATE `smart_scripts` SET `event_flags`=`event_flags`&~1
  WHERE `source_type`=0 AND ((`entryorguid`=80076 AND `id`=3) OR (`entryorguid`=82625 AND `id` IN (2,7))) AND `event_type`=2;

COMMIT;
