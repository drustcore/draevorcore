-- Hotfix DB (draenorcore_hotfixes) - Slow and Steady (36240).
--
-- The quest wants 5x Toxic Umbrafen Herbs (114986), but the item is MaxCount 1 /
-- Stackable 1 - in the client's Item-sparse.db2 (build 21315) as well as in
-- item_sparse here. After the first herb every loot attempt failed with "You
-- can't carry any more of those items", so the quest stopped at 1/5.
-- The server reads item_sparse over the DB2 (DB2Stores.cpp LoadDB2), and every
-- ID in _custom_items is pushed to clients as an Item/Item-sparse hotfix at
-- startup (ObjectMgr hotfix loading), so the client cache follows too.
-- --------------------------------------------------------------------------

START TRANSACTION;

UPDATE `item_sparse` SET `MaxCount`=5, `Stackable`=5 WHERE `ID`=114986 AND `MaxCount`=1 AND `Stackable`=1;

DELETE FROM `_custom_items` WHERE `ID`=114986;
INSERT INTO `_custom_items` (`ID`) VALUES (114986);

COMMIT;
