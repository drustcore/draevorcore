-- Old Friends, New Enemies (35226): "Meet Durotan at Orunai Village" (81733) did not count; Durotan kept vanishing.
-- Durotan (81733, spawn 610112684, respawn 1 s) fires on any non-hostile unit within 8 yd: credit, the unit casts
-- Summon NPCs - Durotan (164519, Frostwolf Fangbrothers) and he despawns. Faction 35 is not hostile to the Grom'kar
-- Deadeyes standing 4 yd from him, so they kept triggering it: he vanished every second, the credit went to them,
-- and they summoned the Fangbrothers.
-- Now only a player on the quest triggers him, and not again while their Fangbrothers are still around (40 yd).
-- Rollback: 2026_09_30_22_world_old_friends_durotan_trigger_rollback.sql
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=81733 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,81733,0,0,9,0,35226,0,0,0,0,'','Durotan - meet trigger only for a player on Old Friends, New Enemies'),
(22,1,81733,0,0,29,0,81698,40,0,1,0,'','Durotan - not again while the player''s Frostwolf Fangbrothers are near');
