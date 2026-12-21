-- Creature::AllLootRemovedFromCorpse used to add two absolute timestamps together,
-- pushing respawn times of looted creatures decades into the future.
-- Drop any respawn timer that is more than 30 days ahead so those creatures respawn.
DELETE FROM `creature_respawn` WHERE `respawnTime` > UNIX_TIMESTAMP() + 30 * 86400;
