-- Corrections to 2026_09_28_21 and 2026_09_28_18, both applied earlier today.
--
-- 1. Loot sign convention, learned from the source.
--
--    src/server/game/Loot/LootMgr.h:125-126
--        chance      = fabs(_chanceOrQuestChance);
--        needs_quest = (_chanceOrQuestChance < 0);
--    and LootMgr.cpp:255-256  `if (chance >= 100.0f) return true;`
--
--    So a negative ChanceOrQuestChance is not 'disabled'. It is a quest drop:
--    the absolute value is the chance, and Loot::AddItem (LootMgr.cpp:513) puts
--    it in QuestItems, where it is greyed out and only becomes lootable for a
--    player who has the quest. A value of 0 is what actually never drops.
--
--    Every quest item in Shadowmoon uses that form - 114986 at -7 on the Moonglow
--    Sporebat, 115013 at -2..-100 across the zone, 112786 at -22, 112738 at -78,
--    113256 at -13, 108490 at -95 - and 29801's 74246 is a pickpocket row at
--    +74 because that one is ordinary loot, not a quest drop.
--
--    21 changed the two fishing rows from -100 to +50 on the theory that -100
--    disabled them. That was wrong twice over: it turned a guaranteed quest drop
--    into a 50% non-quest drop, and it was not needed anyway, because the real
--    break was that no fishing pool referenced loot 6719 or 6720 at all. The two
--    pools added by 21 are the fix; the chance values go back to -100.
--
--    21 also inserted 113192 as +50. Volatile Spore is used by nothing but
--    quest 34784, so it follows the zone convention and becomes -50.
--
-- 2. Quest 33788 could not be completed, and the reason was in our own script.
--
--    Action 33 is SMART_ACTION_CALL_KILLEDMONSTER. SmartScript.cpp:909-948
--    resolves it as: me->GetLootRecipient() first, and only if that yields no
--    player does it fall through to the scripted target. The ghost Fiona (76265)
--    is summoned by spell 153951 from the real Fiona (76204), an NPC, so the
--    closest-player path is what runs. 18 pointed its credits at target 23,
--    SMART_TARGET_OWNER_OR_SUMMONER, which resolves to that NPC - and
--    SmartScript.cpp:932 `if (!IsPlayer(*itr)) continue;` throws it away.
--    The player never received either credit.
--
--    The credits move to target 21, SMART_TARGET_CLOSEST_PLAYER, which is the
--    player standing where the ghost just appeared. The 76256 credit ('Elixir
--    complete') is fixed and a 76995 credit ('Speak with Fiona') is added in the
--    same action list, since 76995 is the second half of objective 1 and nothing
--    anywhere credited it. 76995 is a placeholder entry - 'Kill Credit: Speak to
--    Susanna', InhabitType 3, no spawn, lootid 0 - exactly like 76256.
--
--    The four 'Kill Credit' rows that credit 76265 are deleted: 76265 is the
--    ghost's own entry and is not a quest objective of anything, so they could
--    never do anything.
--
-- 3. Quest 33788's second objective is 'Use the elixir on Gidwin', stored as
--    Type 3 (QUEST_OBJECTIVE_TYPE_NPC_INTERACT). Two things were in the way:
--
--    Player::KilledMonsterCredit (Player.cpp:20895) only advances objectives
--    whose Type is QUEST_OBJECTIVE_TYPE_NPC, so Gidwin's existing spellclick
--    credit for 80862 - smart_scripts entryorguid 80862, event 73, action 33 -
--    does not satisfy a Type 3 objective.
--
--    Type 3 is only ever advanced by Player::TalkedToCreature (Player.cpp:20972),
--    which NPCHandler.cpp:383 calls on gossip hello. Gidwin had npcflag 0, so
--    the client never offers him as gossipable. He gets UNIT_NPC_FLAG_GOSSIP and
--    a one-line menu, which is all the objective needs: TalkedToCreature fires on
--    the click itself, before the menu is even sent.
-- --------------------------------------------------------------------------

START TRANSACTION;

-- 1. loot signs
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=-100 WHERE `Entry`=6720 AND `Item`=114625;
UPDATE `fishing_loot_template` SET `ChanceOrQuestChance`=-100 WHERE `Entry`=6719 AND `Item`=114876;

UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-50 WHERE `Entry`=82328 AND `Item`=113192;
UPDATE `creature_loot_template` SET `ChanceOrQuestChance`=-50 WHERE `Entry`=80018 AND `Item`=113192;

-- 2. quest 33788 kill credits reach the player
DELETE FROM `smart_scripts` WHERE source_type=9 AND entryorguid BETWEEN 7626501 AND 7626504
  AND action_type=33 AND action_param1=76265;
DELETE FROM `smart_scripts` WHERE source_type=9 AND entryorguid=7626505
  AND action_type=33 AND action_param1=76265;

UPDATE `smart_scripts` SET `target_type`=21, `target_param1`=30, `target_param2`=0
  WHERE source_type=9 AND entryorguid=7626505 AND action_type=33 AND action_param1=76256;

DELETE FROM `smart_scripts` WHERE source_type=9 AND entryorguid=7626505
  AND action_type=33 AND action_param1=76995;
INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_phase_mask,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,action_param3,action_param4,action_param5,action_param6,target_type,target_param1,target_param2,target_param3,target_x,target_y,target_z,target_o,comment) VALUES
(7626505,9,7,0,0,0,100,0,0,0,0,0,33,76995,0,0,0,0,0,21,30,0,0,0,0,0,0,'Фиона - Kill Credit (Speak to Fiona)');

-- 3. quest 33788 interact objective: Gidwin must be gossipable
DELETE FROM `gossip_menu_option` WHERE `menu_id`=910012;
DELETE FROM `gossip_menu` WHERE `entry`=910012;
DELETE FROM `npc_text` WHERE `ID`=910012;

INSERT INTO `npc_text` (`ID`,`text0_0`,`lang0`,`prob0`) VALUES
(910012,'Gidwin winces as the unstable elixir takes effect. That ought to teach the brewing a thing or two.',0,0);

INSERT INTO `gossip_menu` (`entry`,`text_id`) VALUES (910012,910012);

INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`box_coded`,`box_money`,`box_text`) VALUES
(910012,0,0,'Hand Gidwin the unstable elixir.',0,0,0,0,0,0,'');

UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=80862 AND `npcflag`=0;
UPDATE `creature_template` SET `gossip_menu_id`=910012 WHERE `entry`=80862 AND `gossip_menu_id`=0;

COMMIT;
