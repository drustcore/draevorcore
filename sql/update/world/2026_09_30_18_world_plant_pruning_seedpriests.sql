-- Plant Pruning (33689 Horde / 36436 Alliance): "Dionor defenders slain" (81721 Dionor Seedpriest, 12).
-- All 36 Seedpriests around Dionor lay on the ground in Permanent Feign Death (NO Stun, Untrackable, Immune) (159474)
-- with IMMUNE_TO_PC | IMMUNE_TO_NPC and the feign-death flags, so they could not be attacked; only the 12 Primal
-- Growths (kill credit 81721) counted. The Seedpriests have combat spells (Dancing Thorns, Nature's Wrath) and a loot
-- table, and the reference has most of them walking; SmartAI cannot clear UNIT_FLAG2_FEIGN_DEATH, so they are now
-- plain hostile defenders. The Primal Growth spawns also lose a sniffed IN_COMBAT | PET_IN_COMBAT spawn flag set.
-- Rollback: 2026_09_30_18_world_plant_pruning_seedpriests_rollback.sql
UPDATE `creature_template` SET `unit_flags`=`unit_flags` & ~536871680, `unit_flags2`=`unit_flags2` & ~1 WHERE `entry`=81721 AND `unit_flags`=536904448 AND `unit_flags2`=33556481;
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=81721 AND `auras`='159474';
UPDATE `creature` SET `unit_flags`=0 WHERE `id`=81769 AND `unit_flags`=526336;
