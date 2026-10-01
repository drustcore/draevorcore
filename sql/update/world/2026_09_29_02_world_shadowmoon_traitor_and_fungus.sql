-- Shadowmoon Valley - The Traitor's True Name (34792) and Fun with Fungus (34784).
--
-- The Traitor's True Name (34792)
--   Planting the focusing lens on the Exarch's Rise works (82604), but nothing
--   there reveals or fights the traitor, so 82834 'Reveal the Traitor' and 82605
--   'Deal with the Traitor' never come. In the reference (uwow) the scene is:
--     * an Othaar (80076) that stands on the Exarch's Rise (area 7121). Its
--       OOC_LOS rows are conditioned on the player having the quest, standing in
--       7121, and 82604 not done (-> 8007600: walk to the lens) or 82604 done and
--       82834 not done (-> 8007601: Fel Aura, turn hostile, credit 82834, attack);
--     * at 2% health (invincible at 1%) 8007602 casts 166672 Socrethar Transform,
--       which summons Socrethar (82625);
--     * Socrethar at 2% runs 8262500 (credit 82605, Demonic Rift 166692); the
--       spellhit sets data 1 on Othaar (who despawns) and despawns Socrethar.
--   Here only Othaar's six SmartAI rows existed: no Exarch's Rise spawn, none
--   of the SmartAI conditions (so the rows would also have fired on the
--   council Othaar), no waypoint, none of the four action lists, and Socrethar
--   had neither AIName nor rows. All of it comes from uwow, except uwow's three
--   ConditionType 41 (quest objective done) rows: this core has no type 41
--   (ConditionMgr stops at 40, DBErrors "Invalid ConditionType 41"), and the lens
--   (GO 233077 -> 166470 -> 166459: KILL_CREDIT2 82604 + SEND_EVENT) leaves no
--   aura or object to test instead. So both Othaar rows need only the quest and
--   the Exarch's Rise: he walks to the lens and unmasks when the player arrives,
--   whether or not the lens is planted yet. The quest still needs all three
--   credits, so it cannot be turned in early. The two focusing-lens
--   gameobjects Socrethar resets are targeted by this database's guids
--   (4916533/233130, 4916530/233077) instead of uwow's.
--   The Exarch's Rise Othaar is spawned in phase 64, which the Shadowmoon phase
--   handler (draenor_shadowmoon_valley.cpp) now grants only while 34792 is
--   taken, so nobody else sees a second Othaar there. Socrethar's two lines were
--   both in group 0 (picked at random); the second one becomes group 1 as the
--   action list expects.
--
-- Fun with Fungus (34784)
--   2026_09_29_00 despawned the Volatile Spore (82328) on spellclick with no
--   delay. 'Capturing' (166018) has a 1 s cast (SpellMisc CastingTimeIndex 4 =
--   1000 ms) and the spore is its target, so the despawn cancelled every capture
--   and no credit ever landed. The spore now goes 1.5 s after the click.
--   The spore is also made friendly (faction 35 instead of 2731). Retail relies
--   on the Shimmershroom Aura (165892, FORCE_REACTION friendly to faction 1674)
--   to make it clickable for 14 s; without it the client treats a right-click on
--   the hostile spore as an attack, which players reported as "the NPC does not
--   work". The spellclick itself still only shows while the quest is taken.
-- --------------------------------------------------------------------------

START TRANSACTION;

-- Fun with Fungus: let the 1 s capture finish before the spore goes
UPDATE `smart_scripts` SET `action_param1`=1500, `comment`='Volatile Spore - On spellclick - Despawn after the 1s capture'
  WHERE `entryorguid`=82328 AND `source_type`=0 AND `id`=2 AND `action_type`=41;
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=82328 AND `faction`=2731;

-- The Traitor's True Name: Othaar on the Exarch's Rise (phase 64 = quest taken)
DELETE FROM `creature` WHERE `guid`=90040331;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`) VALUES
(90040331,80076,1116,6719,7121,1,64,1749.59,-1777.1,156.474,0.713466,60,0,0);

DELETE FROM `waypoints` WHERE `entry`=80076;
INSERT INTO `waypoints` (`entry`,`pointid`,`position_x`,`position_y`,`position_z`,`point_comment`) VALUES
(80076,1,1742.99,-1785.01,156.389,'Exarch Othaar - to the focusing lens');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=80076 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,80076,0,0,9,0,34792,0,0,0,0,'','Exarch Othaar - walk to the lens: The Traitor''s True Name taken'),
(22,1,80076,0,0,23,0,7121,0,0,0,0,'','Exarch Othaar - walk to the lens: player on the Exarch''s Rise'),
(22,2,80076,0,0,9,0,34792,0,0,0,0,'','Exarch Othaar - reveal: The Traitor''s True Name taken'),
(22,2,80076,0,0,23,0,7121,0,0,0,0,'','Exarch Othaar - reveal: player on the Exarch''s Rise');

DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid` IN (8007600,8007601,8007602,8262500);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=82625;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(8007600,9,0,0,0,0,100,0,0,0,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Say Line 1'),
(8007600,9,1,0,0,0,100,0,0,0,0,0,28,130491,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Remove Kneel'),
(8007600,9,2,0,0,0,100,0,2000,2000,0,0,53,0,80076,0,0,0,2,1,0,0,0,0,0,0,0,'Exarch Othaar - Start Waypoint to the lens'),
(8007601,9,0,0,0,0,100,0,0,0,0,0,1,3,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Say Line 3'),
(8007601,9,1,0,0,0,100,0,0,0,0,0,11,166497,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Cast Fel Aura'),
(8007601,9,2,0,0,0,100,0,8000,8000,0,0,2,14,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Set Faction Hostile'),
(8007601,9,3,0,0,0,100,0,0,0,0,0,33,82834,0,0,0,0,0,16,0,0,0,0,0,0,0,'Exarch Othaar - Kill Credit Reveal the Traitor'),
(8007601,9,4,0,0,0,100,0,0,0,0,0,49,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Exarch Othaar - Start Attack'),
(8007602,9,0,0,0,0,100,0,0,0,0,0,103,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Set Root'),
(8007602,9,1,0,0,0,100,0,0,0,0,0,11,166650,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Cast Demonic Bulwark'),
(8007602,9,2,0,0,0,100,0,0,0,0,0,1,8,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Say Line 8'),
(8007602,9,3,0,0,0,100,0,0,0,0,0,11,74878,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Cast Grow'),
(8007602,9,4,0,0,0,100,0,0,0,0,0,11,178500,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Cast Socrethar Transform Cosmetic'),
(8007602,9,5,0,0,0,100,0,8000,8000,0,0,11,166672,0,0,0,0,0,1,0,0,0,0,0,0,0,'Exarch Othaar - Cast Socrethar Transform (summons 82625)'),
(8262500,9,0,0,0,0,100,0,0,0,0,0,33,82605,0,0,0,0,0,16,0,0,0,0,0,0,0,'Socrethar - Kill Credit Deal with the Traitor'),
(8262500,9,1,0,0,0,100,0,0,0,0,0,8,0,1,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - React Passive'),
(8262500,9,2,0,0,0,100,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - Say Line 0'),
(8262500,9,3,0,0,0,100,0,0,0,0,0,11,166650,0,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - Cast Demonic Bulwark'),
(8262500,9,4,0,0,0,100,0,0,0,0,0,103,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - Set Root'),
(8262500,9,5,0,0,0,100,0,6000,6000,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - Say Line 1'),
(8262500,9,6,0,0,0,100,0,0,0,0,0,11,166692,0,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - Cast Demonic Rift'),
(82625,0,0,0,54,0,100,0,0,0,0,0,49,0,0,0,0,0,0,21,50,0,0,0,0,0,0,'Socrethar - Just Summoned - Start Attack'),
(82625,0,1,0,11,0,100,0,0,0,0,0,42,0,1,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - Set Invincibility HP 1%'),
(82625,0,2,0,2,0,100,0,0,2,0,0,80,8262500,1,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - At 2% HP - Action List'),
(82625,0,3,0,8,0,100,0,166692,0,0,0,45,1,1,0,0,0,0,19,80076,100,0,0,0,0,0,'Socrethar - On Demonic Rift - Set Data 1 on Othaar (despawn)'),
(82625,0,4,0,8,0,100,0,166692,0,0,0,99,3,0,0,0,0,0,14,4916533,233130,0,0,0,0,0,'Socrethar - On Demonic Rift - Reset focusing lens'),
(82625,0,5,0,8,0,100,0,166692,0,0,0,99,3,0,0,0,0,0,14,4916530,233077,0,0,0,0,0,'Socrethar - On Demonic Rift - Reset focusing lens'),
(82625,0,6,0,8,0,100,0,166692,0,0,0,41,100,0,0,0,0,0,1,0,0,0,0,0,0,0,'Socrethar - On Demonic Rift - Despawn'),
(82625,0,7,0,2,0,100,0,0,2,0,0,33,82605,0,0,0,0,0,24,0,0,0,0,0,0,0,'Socrethar - At 2% HP - Kill Credit (threat list)'),
(82625,0,8,0,8,0,100,0,166692,0,0,0,33,82605,0,0,0,0,0,24,0,0,0,0,0,0,0,'Socrethar - On Demonic Rift - Kill Credit (threat list)');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=82625 AND `AIName`='';

UPDATE `creature_text` SET `groupid`=1, `id`=0 WHERE `entry`=82625 AND `groupid`=0 AND `id`=1;

COMMIT;
