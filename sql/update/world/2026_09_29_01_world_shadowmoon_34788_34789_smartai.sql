-- Shadowmoon Valley - Friend of the Exarchs (34788) and Speaker for the Dead (34789).
--
-- Both quests were "fixed" on 2026-09-28 with SmartAI rows on creatures whose
-- AIName was left empty, so those rows are never loaded and nothing happens.
--
-- Friend of the Exarchs (34788), objective 83451 'Choose a Follower'
--   2026_09_28_19 gave Exarch Naielle (80079) gossip menu 17120 and six SmartAI
--   rows (gossip select -> cast 171655/171656/171657 + credit 83451), but not
--   AIName. The menu shows, picking a follower does nothing. The three spells
--   carry the credit themselves (SpellEffect.dbc: effect 90 KILL_CREDIT 83451 +
--   effect 16 QUEST_COMPLETE 35628/35626/35629), so SmartAI is all that is missing.
--
-- Speaker for the Dead (34789), objective 82548 'Defend Hataaru's Spirit'
--   The credit is in Exarch Maladaar's (88972) action list 8897203, which runs on
--   SMART_EVENT_DATA_SET 3. Data 3 is set by the Spirit of Hataaru (82545, summoned
--   by 8897202 once Shrakun dies) from its own action list 8254500, which it
--   starts when it reaches the end of waypoint path 82545. In this database the
--   spirit had its four SmartAI rows but no AIName, no path and no 8254500 list,
--   and 8254500 summons the Tormentor Imps (82544) through a summon group that did
--   not exist either. All of it is restored from the reference (uwow), plus
--   Shrakun's (82543) one-point path, whose end starts Maladaar's dialogue (data 1)
--   and makes Shrakun attackable.
-- --------------------------------------------------------------------------

START TRANSACTION;

-- Friend of the Exarchs
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=80079 AND `AIName`='';

-- Speaker for the Dead
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=82545 AND `AIName`='';

DELETE FROM `waypoints` WHERE `entry` IN (82543,82545);
INSERT INTO `waypoints` (`entry`,`pointid`,`position_x`,`position_y`,`position_z`,`point_comment`) VALUES
(82543,1,1490.68,-2191.77,92.8642,'Shrakun'),
(82545,1,1491.7,-2190.23,94.4734,'Spirit of Hataaru');

DELETE FROM `smart_scripts` WHERE `entryorguid`=8254500 AND `source_type`=9;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(8254500,9,0,0,0,0,100,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Say Line 0'),
(8254500,9,1,0,0,0,100,0,0,0,0,0,107,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Summon Group 0 (Tormentor Imps)'),
(8254500,9,2,0,0,0,100,0,6000,6000,0,0,1,4,0,0,0,0,0,19,88972,100,0,0,0,0,0,'Exarch Maladaar - Say Line 4'),
(8254500,9,3,0,0,0,100,0,5000,5000,0,0,1,1,0,0,0,0,0,19,77582,100,0,0,0,0,0,'Soulbinder Nyami - Say Line 1'),
(8254500,9,4,0,0,0,100,0,13000,13000,0,0,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Say Line 1'),
(8254500,9,5,0,0,0,100,0,4000,4000,0,0,1,5,0,0,0,0,0,19,88972,100,0,0,0,0,0,'Exarch Maladaar - Say Line 5'),
(8254500,9,6,0,0,0,100,0,3000,3000,0,0,1,2,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Say Line 2'),
(8254500,9,7,0,0,0,100,0,1000,1000,0,0,1,3,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Say Line 3'),
(8254500,9,8,0,0,0,100,0,6000,6000,0,0,11,166339,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Cast Ping'),
(8254500,9,9,0,0,0,100,0,0,0,0,0,45,3,3,0,0,0,0,19,88972,100,0,0,0,0,0,'Spirit of Hataaru - Set Data 3 on Exarch Maladaar (credit 82548)'),
(8254500,9,10,0,0,0,100,0,0,0,0,0,28,166253,0,0,0,0,0,19,88972,100,0,0,0,0,0,'Exarch Maladaar - Remove Spiritbinding'),
(8254500,9,11,0,0,0,100,0,0,0,0,0,28,166253,0,0,0,0,0,19,77582,100,0,0,0,0,0,'Soulbinder Nyami - Remove Spiritbinding'),
(8254500,9,12,0,0,0,100,0,0,0,0,0,41,0,0,0,0,0,0,1,0,0,0,0,0,0,0,'Spirit of Hataaru - Despawn');

DELETE FROM `creature_summon_groups` WHERE `summonerId`=82545 AND `summonerType`=0;
INSERT INTO `creature_summon_groups` (`summonerId`,`summonerType`,`groupId`,`entry`,`position_x`,`position_y`,`position_z`,`orientation`,`summonType`,`summonTime`) VALUES
(82545,0,0,82544,1486.06,-2198.95,88.8682,0.912572,1,120000),
(82545,0,0,82544,1478.7,-2182.59,88.8686,5.49755,1,120000),
(82545,0,0,82544,1504.62,-2186.79,88.8683,3.36333,1,120000),
(82545,0,0,82544,1477.54,-2190.9,88.8675,0.0819039,1,120000),
(82545,0,0,82544,1503.88,-2193.35,88.8683,2.79375,1,120000);

COMMIT;
