-- Rollback of 2026_09_30_00_hotfixes_ravager_grub.sql
DELETE FROM `item_sparse` WHERE `ID`=111934;
DELETE FROM `_custom_items` WHERE `ID`=111934;
