-- Rollback of 2026_09_30_19_world_plant_pruning_turn_in.sql
UPDATE `quest_template` SET `SpecialFlags`=`SpecialFlags` | 2 WHERE `Id`=33689;
