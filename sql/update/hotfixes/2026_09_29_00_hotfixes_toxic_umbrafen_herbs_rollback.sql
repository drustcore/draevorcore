-- Rollback for 2026_09_29_00_hotfixes_toxic_umbrafen_herbs.sql (hotfix DB)

START TRANSACTION;

UPDATE `item_sparse` SET `MaxCount`=1, `Stackable`=1 WHERE `ID`=114986 AND `MaxCount`=5 AND `Stackable`=5;
DELETE FROM `_custom_items` WHERE `ID`=114986;

COMMIT;
