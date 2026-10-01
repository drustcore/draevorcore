-- Shadowmoon Valley - Cooking With Unstable Herbs (33788), Fiona's Caravan. Still reported broken after
-- 2026_09_28_18 / _23: after "I'm ready, Fiona." nothing guides the player and the elixir never completes.
--
-- Why the retail chain cannot run on this core (DBErrors.log + SpellInfo.cpp):
--   * 153951 'Summon Susanna' summons the ghost Fiona 76265, but her script is dead on load: action 207
--     (personal visibility) is not handled, and waypoint paths 76265 / 7626500 do not exist, so the
--     "walk to the cauldron -> start" step is skipped and nothing else ever starts.
--   * Each ingredient's 'X Added' -> 'Kill Credit' spell ends in 153997 'General Trigger', target 120, which is
--     TARGET_SELECT_CATEGORY_NYI here - it never reaches the ghost, so her SPELLHIT steps can never fire.
--   * Fiona 76204's four lines were all in text group 0, so her quest lines were random or silent.
--
-- New flow, all on the real Fiona (always spawned) and the ingredient GOs; no summon, no waypoints:
--   "I'm ready, Fiona."  -> credit 'Speak with Fiona', player gets 'Herb Chosen' (11 s, retail timer),
--                           Fiona says the hint + boss whisper naming the object to click.
--   Moonlit Herb -> Riverbeast Heart -> Riotvine -> Swamplighter Venom: the right object advances the step and
--                           Fiona asks for the next one; the last one credits 'Elixir complete' and sends the
--                           player to Gidwin (his TALKTO objective is credited by gossip hello).
--   Wrong object / timer ran out -> "Oh no! ... new batch." + whisper to speak with Fiona again. The old
--                           script failed the quest here; this one just restarts.
-- The ghost's 76265 rows are left in place (nothing summons her now).
-- Needs the SmartGameObjectAI::ReportUse core change (GOSSIP_HELLO event_param1 1 = GO use only); without it every
-- ingredient click runs twice and the second run restarts the brew right after the first one advanced it.

-- 1) Fiona's texts. Her four existing lines all sat in group 0 while her SmartAI says groups 0-3, so group 0
--    picked one of the four at random and groups 1-3 said nothing. Each line gets its own group (= its id).
UPDATE `creature_text` SET `groupid`=`id` WHERE `entry`=76204 AND `groupid`=0 AND `id` BETWEEN 1 AND 3;
UPDATE `locales_creature_text` SET `textGroup`=`id` WHERE `entry`=76204 AND `textGroup`=0 AND `id` BETWEEN 1 AND 3;
--    New lines: the brewing lines of the ghost Fiona (76265), plus boss whispers naming the object to click.
DELETE FROM `creature_text` WHERE `entry`=76204 AND `groupid` BETWEEN 4 AND 18;
INSERT INTO `creature_text` (`entry`,`groupid`,`id`,`text`,`type`,`language`,`probability`,`emote`,`duration`,`sound`,`comment`) VALUES
(76204,4,0,'Let''s get cooking!',12,0,100,1,0,0,'Fiona - 33788 start'),
(76204,5,0,'How about something that''ll give it a nice glow!',12,0,100,1,0,0,'Fiona - 33788 ask Moonlit Herb'),
(76204,6,0,'Throw in something meaty!',12,0,100,1,0,0,'Fiona - 33788 ask Riverbeast Heart'),
(76204,7,0,'Okay, how about something that''ll stir it up and wriggle around!',12,0,100,1,0,0,'Fiona - 33788 ask Riotvine'),
(76204,8,0,'Let''s add in something dangerous... maybe even toxic!',12,0,100,1,0,0,'Fiona - 33788 ask Swamplighter Venom'),
(76204,9,0,'That''s the stuff!',12,0,100,0,0,0,'Fiona - 33788 right ingredient'),
(76204,9,1,'Nicely done!',12,0,100,0,0,0,'Fiona - 33788 right ingredient'),
(76204,9,2,'Perfect!',12,0,100,0,0,0,'Fiona - 33788 right ingredient'),
(76204,9,3,'Good job!',12,0,100,0,0,0,'Fiona - 33788 right ingredient'),
(76204,10,0,'We did it! This elixir should do the trick.',12,0,100,4,0,0,'Fiona - 33788 elixir done'),
(76204,11,0,'Here, give this to Gidwin. Hopefully this works.',12,0,100,1,0,0,'Fiona - 33788 elixir done'),
(76204,12,0,'Oh no! That wasn''t quite right. Let''s just whip up a new batch.',12,0,100,1,0,0,'Fiona - 33788 wrong ingredient / too slow'),
(76204,13,0,'Quickly, click the Moonlit Herb next to the cauldron!',42,0,100,0,0,0,'Fiona - 33788 guide'),
(76204,14,0,'Quickly, click the Riverbeast Heart next to the cauldron!',42,0,100,0,0,0,'Fiona - 33788 guide'),
(76204,15,0,'Quickly, click the Riotvine next to the cauldron!',42,0,100,0,0,0,'Fiona - 33788 guide'),
(76204,16,0,'Quickly, click the Swamplighter Venom next to the cauldron!',42,0,100,0,0,0,'Fiona - 33788 guide'),
(76204,17,0,'Speak with Gidwin Goldbraids to give him the elixir.',42,0,100,0,0,0,'Fiona - 33788 guide'),
(76204,18,0,'Speak with Fiona to start a new batch.',42,0,100,0,0,0,'Fiona - 33788 guide');

-- 2) Fiona 76204: 'I'm ready, Fiona.' starts the brew herself instead of casting 153951 (whose ghost never moves).
--    Accept says 'Let me know when you're ready!' (was the reward line), reward says the thank-you line.
DELETE FROM `smart_scripts` WHERE `entryorguid`=76204 AND `source_type`=0 AND `id` BETWEEN 4 AND 30;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(76204,0,4,0,19,0,100,0,33788,0,0,0,1,2,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - On 33788 accepted - Say ''Let me know when you''re ready!'''),
(76204,0,5,6,62,0,100,0,16242,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - On gossip 16242/0 - Close gossip'),
(76204,0,6,7,61,0,100,0,0,0,0,0,33,76995,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Credit ''Speak with Fiona'''),
(76204,0,7,8,61,0,100,0,0,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Remove Heart Chosen (restart)'),
(76204,0,8,9,61,0,100,0,0,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Remove Frond Chosen (restart)'),
(76204,0,9,10,61,0,100,0,0,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Remove Venom Chosen (restart)'),
(76204,0,10,11,61,0,100,0,0,0,0,0,75,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Add Herb Chosen (step 1)'),
(76204,0,11,12,61,0,100,0,0,0,0,0,1,4,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Say ''Let''s get cooking!'''),
(76204,0,12,13,61,0,100,0,0,0,0,0,1,5,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Say ask for Moonlit Herb'),
(76204,0,13,0,61,0,100,0,0,0,0,0,1,13,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - Link - Whisper click Moonlit Herb'),
(76204,0,14,0,20,0,100,0,33788,0,0,0,1,3,0,0,0,0,0,7,0,0,0,0,0,0,0,'Fiona - On 33788 rewarded - Say thank-you line');

-- 3) Ingredient GOs. The current step is the 11 s 'X Chosen' aura on the player (retail timer). Right GO: next
--    step (or 'Elixir complete'). Wrong GO or timer ran out: Fiona starts over, the quest is NOT failed.
--    SmartGameObjectAI runs before the GO's own 'Add X' spell, which later removes only its own X Chosen aura.
--    event_param1 1 = GO use only: the client also sends CMSG_GAMEOBJ_REPORT_USE for the same click, and a second
--    GOSSIP_HELLO would see the step already advanced and take the wrong/late path (SpellHandler.cpp, SmartScript.cpp).
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (225955,226001,226002,225941,225943,225942);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (225955,226001,226002,225941,225943,225942) AND `source_type`=1;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(225955,1,0,1,64,0,100,0,1,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Wrong ingredient / too slow - Remove Chosen aura'),
(225955,1,1,2,61,0,100,0,0,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225955,1,2,3,61,0,100,0,0,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225955,1,3,4,61,0,100,0,0,0,0,0,1,12,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''Oh no! ... new batch'''),
(225955,1,4,0,61,0,100,0,0,0,0,0,1,18,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with her again'),
(225955,1,10,11,64,0,100,0,1,0,0,0,28,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Right ingredient - Remove own Chosen aura'),
(225955,1,11,12,61,0,100,0,0,0,0,0,75,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Add next Chosen aura'),
(225955,1,12,13,61,0,100,0,0,0,0,0,1,9,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona praise'),
(225955,1,13,14,61,0,100,0,0,0,0,0,1,6,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona asks for next ingredient'),
(225955,1,14,0,61,0,100,0,0,0,0,0,1,14,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers next object'),
(226001,1,0,1,64,0,100,0,1,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Wrong ingredient / too slow - Remove Chosen aura'),
(226001,1,1,2,61,0,100,0,0,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(226001,1,2,3,61,0,100,0,0,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(226001,1,3,4,61,0,100,0,0,0,0,0,1,12,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''Oh no! ... new batch'''),
(226001,1,4,0,61,0,100,0,0,0,0,0,1,18,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with her again'),
(226001,1,10,11,64,0,100,0,1,0,0,0,28,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Right ingredient - Remove own Chosen aura'),
(226001,1,11,12,61,0,100,0,0,0,0,0,75,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Add next Chosen aura'),
(226001,1,12,13,61,0,100,0,0,0,0,0,1,9,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona praise'),
(226001,1,13,14,61,0,100,0,0,0,0,0,1,6,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona asks for next ingredient'),
(226001,1,14,0,61,0,100,0,0,0,0,0,1,14,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers next object'),
(226002,1,0,1,64,0,100,0,1,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Wrong ingredient / too slow - Remove Chosen aura'),
(226002,1,1,2,61,0,100,0,0,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(226002,1,2,3,61,0,100,0,0,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(226002,1,3,4,61,0,100,0,0,0,0,0,1,12,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''Oh no! ... new batch'''),
(226002,1,4,0,61,0,100,0,0,0,0,0,1,18,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with her again'),
(226002,1,10,11,64,0,100,0,1,0,0,0,28,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Right ingredient - Remove own Chosen aura'),
(226002,1,11,12,61,0,100,0,0,0,0,0,75,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Add next Chosen aura'),
(226002,1,12,13,61,0,100,0,0,0,0,0,1,9,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona praise'),
(226002,1,13,14,61,0,100,0,0,0,0,0,1,6,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona asks for next ingredient'),
(226002,1,14,0,61,0,100,0,0,0,0,0,1,14,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers next object'),
(225941,1,0,1,64,0,100,0,1,0,0,0,28,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Wrong ingredient / too slow - Remove Chosen aura'),
(225941,1,1,2,61,0,100,0,0,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225941,1,2,3,61,0,100,0,0,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225941,1,3,4,61,0,100,0,0,0,0,0,1,12,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''Oh no! ... new batch'''),
(225941,1,4,0,61,0,100,0,0,0,0,0,1,18,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with her again'),
(225941,1,10,11,64,0,100,0,1,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Right ingredient - Remove own Chosen aura'),
(225941,1,11,12,61,0,100,0,0,0,0,0,75,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Add next Chosen aura'),
(225941,1,12,13,61,0,100,0,0,0,0,0,1,9,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona praise'),
(225941,1,13,14,61,0,100,0,0,0,0,0,1,7,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona asks for next ingredient'),
(225941,1,14,0,61,0,100,0,0,0,0,0,1,15,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers next object'),
(225943,1,0,1,64,0,100,0,1,0,0,0,28,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Wrong ingredient / too slow - Remove Chosen aura'),
(225943,1,1,2,61,0,100,0,0,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225943,1,2,3,61,0,100,0,0,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225943,1,3,4,61,0,100,0,0,0,0,0,1,12,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''Oh no! ... new batch'''),
(225943,1,4,0,61,0,100,0,0,0,0,0,1,18,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with her again'),
(225943,1,10,11,64,0,100,0,1,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Right ingredient - Remove own Chosen aura'),
(225943,1,11,12,61,0,100,0,0,0,0,0,75,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Add next Chosen aura'),
(225943,1,12,13,61,0,100,0,0,0,0,0,1,9,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona praise'),
(225943,1,13,14,61,0,100,0,0,0,0,0,1,8,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona asks for next ingredient'),
(225943,1,14,0,61,0,100,0,0,0,0,0,1,16,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers next object'),
(225942,1,0,1,64,0,100,0,1,0,0,0,28,153960,0,0,0,0,0,7,0,0,0,0,0,0,0,'Wrong ingredient / too slow - Remove Chosen aura'),
(225942,1,1,2,61,0,100,0,0,0,0,0,28,153969,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225942,1,2,3,61,0,100,0,0,0,0,0,28,153957,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Remove Chosen aura'),
(225942,1,3,4,61,0,100,0,0,0,0,0,1,12,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''Oh no! ... new batch'''),
(225942,1,4,0,61,0,100,0,0,0,0,0,1,18,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with her again'),
(225942,1,10,11,64,0,100,0,1,0,0,0,28,153959,0,0,0,0,0,7,0,0,0,0,0,0,0,'Right ingredient - Remove own Chosen aura'),
(225942,1,11,12,61,0,100,0,0,0,0,0,33,76256,0,0,0,0,0,7,0,0,0,0,0,0,0,'Link - Credit ''Elixir complete'''),
(225942,1,12,13,61,0,100,0,0,0,0,0,1,10,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''We did it!'''),
(225942,1,13,14,61,0,100,0,0,0,0,0,1,11,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona ''give this to Gidwin'''),
(225942,1,14,0,61,0,100,0,0,0,0,0,1,17,0,0,0,0,0,19,76204,30,0,0,0,0,0,'Link - Fiona whispers speak with Gidwin');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (225955,226001,226002,225941,225943,225942) AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,11,225955,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - right one only while on the quest'),
(22,11,225955,1,0,1,0,153960,0,0,0,0,'','33788 ingredient - right one only while its Chosen aura is up'),
(22,1,225955,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - wrong/late only while on the quest'),
(22,1,225955,1,0,1,0,153960,0,0,1,0,'','33788 ingredient - wrong/late when its Chosen aura is not up'),
(22,11,226001,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - right one only while on the quest'),
(22,11,226001,1,0,1,0,153960,0,0,0,0,'','33788 ingredient - right one only while its Chosen aura is up'),
(22,1,226001,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - wrong/late only while on the quest'),
(22,1,226001,1,0,1,0,153960,0,0,1,0,'','33788 ingredient - wrong/late when its Chosen aura is not up'),
(22,11,226002,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - right one only while on the quest'),
(22,11,226002,1,0,1,0,153960,0,0,0,0,'','33788 ingredient - right one only while its Chosen aura is up'),
(22,1,226002,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - wrong/late only while on the quest'),
(22,1,226002,1,0,1,0,153960,0,0,1,0,'','33788 ingredient - wrong/late when its Chosen aura is not up'),
(22,11,225941,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - right one only while on the quest'),
(22,11,225941,1,0,1,0,153969,0,0,0,0,'','33788 ingredient - right one only while its Chosen aura is up'),
(22,1,225941,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - wrong/late only while on the quest'),
(22,1,225941,1,0,1,0,153969,0,0,1,0,'','33788 ingredient - wrong/late when its Chosen aura is not up'),
(22,11,225943,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - right one only while on the quest'),
(22,11,225943,1,0,1,0,153957,0,0,0,0,'','33788 ingredient - right one only while its Chosen aura is up'),
(22,1,225943,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - wrong/late only while on the quest'),
(22,1,225943,1,0,1,0,153957,0,0,1,0,'','33788 ingredient - wrong/late when its Chosen aura is not up'),
(22,11,225942,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - right one only while on the quest'),
(22,11,225942,1,0,1,0,153959,0,0,0,0,'','33788 ingredient - right one only while its Chosen aura is up'),
(22,1,225942,1,0,9,0,33788,0,0,0,0,'','33788 ingredient - wrong/late only while on the quest'),
(22,1,225942,1,0,1,0,153959,0,0,1,0,'','33788 ingredient - wrong/late when its Chosen aura is not up');

-- 4) 'I'm ready, Fiona.' and 'Hand Gidwin the unstable elixir.' only while on the quest; Gidwin's option closes
--    the window (his TALKTO objective is credited by the gossip hello itself, NPCHandler.cpp).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (16242,910012) AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16242,0,0,0,9,0,33788,0,0,0,0,'','Fiona - I''m ready only while on 33788'),
(15,910012,0,0,0,9,0,33788,0,0,0,0,'','Gidwin - hand elixir only while on 33788');
DELETE FROM `smart_scripts` WHERE `entryorguid`=80862 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(80862,0,2,0,62,0,100,0,910012,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Gidwin - On gossip 910012/0 - Close gossip');

-- 5) The ingredients' 'Add X' spells aim at the nearby-entry dest (target 46) but had no target condition, so the
--    throw landed on whatever was closest. Point them at Eyesley's Cauldron (76254).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (153928,153932,153934,153970);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,153928,0,0,31,0,3,76254,0,0,0,'','Add Riverbeast Heart - target Eyesley''s Cauldron'),
(13,1,153932,0,0,31,0,3,76254,0,0,0,'','Add Sporebat Venom - target Eyesley''s Cauldron'),
(13,1,153934,0,0,31,0,3,76254,0,0,0,'','Add Poisonvine Frond - target Eyesley''s Cauldron'),
(13,1,153970,0,0,31,0,3,76254,0,0,0,'','Add Moonlit Herb - target Eyesley''s Cauldron');
