-- Fix: "Diamonds Are Forever" (36380) could never be completed.
-- Objective 274744 needs kill credit 85322 "Diamonds Are Forever Credit". Nothing granted it:
-- spell 170399 "Diamonds Are Forever Quest Credit" (SpellEffect 90 KILL_CREDIT misc 85322, target
-- caster) exists in DBC but nothing casts it, and the bunny spawned by 2026_09_28_04 (guid 90040100)
-- is a friendly, non-attackable credit NPC, so standing next to it gives nothing.
--
-- Credit is now given by a quest start script: Gem Grinder Orolak (85106) "crafts" for 8 seconds
-- (EMOTE_STATE_USE_STANDING), then the accepting player receives credit 85322. quest_start_scripts
-- run per accept (Player::AddQuest -> Map::ScriptsStart), so overlapping accepts from several
-- players don't cancel each other the way a shared SmartAI actionlist would.
--
-- Also:
--  * PrevQuestId 36378: the quest had no prerequisite (NextQuestIdChain on 36378 only blocks while
--    36378 is still in the log), so once completable it would hand out Gem Boutique Level 1 and the
--    pendant to anyone who talks to Orolak.
--  * OfferRewardText was NULL; restored from LegionCore_world_2020_04_25.sql.
--  * The useless credit bunny spawn from 2026_09_28_04 is removed.

DELETE FROM `creature` WHERE `guid`=90040100 AND `id`=85322;

UPDATE `quest_template` SET
  `PrevQuestId`=36378,
  `StartScript`=36380,
  `OfferRewardText`='Thank you for your help $n, please take this pendant along with a copy of my research.$B$BI hope these will prove useful in helping you to better understand the secrets of Draenic gems.$B$BUntil we meet again, friend.'
WHERE `Id`=36380;

DELETE FROM `quest_start_scripts` WHERE `id`=36380;
INSERT INTO `quest_start_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`) VALUES
(36380,0,1,69,1,0,0,0,0,0),    -- SCRIPT_COMMAND_EMOTE: Orolak emote state USE_STANDING (crafting)
(36380,8,1,0,1,0,0,0,0,0),     -- SCRIPT_COMMAND_EMOTE: Orolak emote state back to none
(36380,8,8,85322,0,0,0,0,0,0); -- SCRIPT_COMMAND_KILL_CREDIT: personal credit 85322 to the player
