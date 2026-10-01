-- Rollback of 2026_09_30_01_hotfixes_remove_hide_range.sql
UPDATE `spell_misc` SET `RangeIndex`=254 WHERE `ID`=145088 AND `RangeIndex`=12;
