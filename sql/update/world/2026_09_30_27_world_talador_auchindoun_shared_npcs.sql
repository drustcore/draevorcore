-- Into the Heart of Madness (34157) and the Talador Auchindoun finale are shared by both factions: 34157 is open to
-- all races (as in the reference), and the Horde's Destination: Unknown (34564) follows it, given by Soulbinder Nyami
-- and turned in to Soulbinder Tuulani. Exarch Maladaar (75392, starts 34157), Nyami (77582, ends 34157 and the Horde
-- 34158, starts 34564) and Tuulani (79434, ends 34564) were faction 534 (Alliance Generic), which Horde characters see
-- as hostile, so the Horde could not take or turn in any of these. They are now faction 35 (friendly to both).
-- Both Destination: Unknown versions (34154 Alliance, 34564 Horde) also need 34157 first again, as in the reference.
-- (Exarch Maladaar 75119 at the tomb, the Alliance Nightmare in the Tomb turn-in, is a different entry and unchanged.)
-- Rollback: 2026_09_30_27_world_talador_auchindoun_shared_npcs_rollback.sql
UPDATE `creature_template` SET `faction`=35 WHERE `entry` IN (75392,77582,79434) AND `faction`=534;
UPDATE `quest_template` SET `PrevQuestId`=34157 WHERE `Id` IN (34154,34564) AND `PrevQuestId`=0;
