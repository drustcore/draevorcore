-- Cut 'Em Out! (36516): Gaoda's Skinning Knife (116246) casts Remove Hide (171204) on the nearest Wooly Clefthoof.
-- Its range (SpellRange 254) is 1 yd, and the server measures it from the clefthoof's edge (combat reach 5), so players
-- standing at the side of the big model got no target and no hide. Server-side range -> 12 'Interact Range' (5 yd).
-- SpellMisc 145088 belongs to 171204 only. The row is not listed in _hotfixs, so clients are not sent a change.
-- Rollback: 2026_09_30_01_hotfixes_remove_hide_range_rollback.sql
UPDATE `spell_misc` SET `RangeIndex`=12 WHERE `ID`=145088 AND `RangeIndex`=254;
