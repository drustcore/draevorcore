-- Shadowmoon Valley - The Dark Side of the Moon (34054 / 35093), follow-up to 2026_09_30_05: Yrel (76290) is visible
-- now, but standing next to her did nothing.
--
-- Her scene only started from SMART_EVENT_OOC_LOS (player within 10 yd) and gave 'Find Velen and Yrel' (73313)
-- at point 4 of path 762900 to players within 20 yd of her. All of those rows run once per spawn, so one approach
-- that did not end with the player next to her at point 4 (e.g. a .go that lands 8 yd from her, which fires the
-- event at once) used the scene up until she respawns, and nothing told the player to follow her.
--
-- The scene is started from her gossip instead: "I am ready. Show me where Ner'zhul is." while either quest is taken
-- and not complete -> close gossip, her "Over here, hero..." line, credit 73313 to the player, data 1 to Ner'zhul
-- (76268), whose list 762680 summons Arkeddon at (700.5, 193.2, 90.6) about 22 s later (made attackable 8 s after
-- the summon by 2026_09_30_05). Her spawn is 118 yd from Ner'zhul, so the data target range is 200 yd (was 100 yd
-- from path point 4). Rows 5-11 (reactions to Ner'zhul's data, reset invisibility) are unchanged.
--
-- Rollback: 2026_09_30_08_world_dark_side_of_the_moon_yrel_gossip_rollback.sql

DELETE FROM `npc_text` WHERE `ID`=910290;
INSERT INTO `npc_text` (`ID`,`text0_0`,`lang0`,`prob0`) VALUES
(910290,'Ner''zhul is meeting with Grommash Hellscream on the altar above us. Stay close, hero - we must see what they are planning.',0,0);

DELETE FROM `gossip_menu` WHERE `entry`=910290;
INSERT INTO `gossip_menu` (`entry`,`text_id`) VALUES (910290,910290);

DELETE FROM `gossip_menu_option` WHERE `menu_id`=910290;
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES
(910290,0,0,'I am ready. Show me where Ner''zhul is.',0,0,0,0,0,0,'');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=910290;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,910290,0,0,0,9,0,35093,0,0,0,0,'','Yrel - start the scene while 35093 is taken'),
(15,910290,0,0,0,28,0,35093,0,0,1,0,'','Yrel - start the scene until 35093 is complete'),
(15,910290,0,0,1,9,0,34054,0,0,0,0,'','Yrel - start the scene while 34054 is taken'),
(15,910290,0,0,1,28,0,34054,0,0,1,0,'','Yrel - start the scene until 34054 is complete');

UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `gossip_menu_id`=910290 WHERE `entry`=76290 AND `gossip_menu_id`=0;

DELETE FROM `smart_scripts` WHERE `entryorguid`=76290 AND `source_type`=0 AND `id` IN (0,1,2,3,4,12,13,14,15,16);
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(76290,0,13,14,62,0,100,0,910290,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Yrel - On gossip 910290/0 - Close gossip'),
(76290,0,14,15,61,0,100,0,0,0,0,0,1,1,0,0,0,0,0,7,0,0,0,0,0,0,0,'Yrel - Link - Say ''Over here, hero...'''),
(76290,0,15,16,61,0,100,0,0,0,0,0,33,73313,0,0,0,0,0,7,0,0,0,0,0,0,0,'Yrel - Link - Credit ''Find Velen and Yrel at the Terrace of the Stars'''),
(76290,0,16,0,61,0,100,0,0,0,0,0,45,0,1,0,0,0,0,11,76268,200,0,0,0,0,0,'Yrel - Link - Set data 1 on Ner''zhul (summons Arkeddon)');
