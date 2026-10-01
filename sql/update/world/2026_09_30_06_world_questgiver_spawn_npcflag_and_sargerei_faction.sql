-- Quest turn-in marks missing, reported for Wanted: Maa'run's Hoof (33836) and Garrison Campaign: The Sargerei (35186).
--
-- 1) Orrin (82227, ender of 33836) shows no "?" and offers no quest: his spawn row has creature.npcflag 128 (vendor)
--    and ObjectMgr::ChooseCreatureFlags uses a non-zero spawn npcflag instead of the template's (130 = questgiver
--    + vendor), so UNIT_NPC_FLAG_QUESTGIVER never reaches the client. Same pattern on 31 spawns of 29 quest
--    starters/enders whose template has the questgiver bit and whose spawn override drops it (12 in Draenor, e.g.
--    Percy 79748, Exarch Akama 80078, Haephest 80827, Rangari Sheera 81324, Killga 82622, Garaal 84492, Artificer
--    Baleera 84830, Axe-Shaper Kugra 78989, and in Lunarfall Sergeant Crowler 78564/88223, Arsenio Zerep 80159,
--    Foreman Zipfizzle 81912). The questgiver bit is added to those spawn rows; their other override bits stay.
--
-- 2) 35185 and 35186 are the two faction versions of "Garrison Campaign: The Sargerei", both offered by Khadgar's
--    Servant (83858) at garrison level 3 and ended by Archmage Modera (88276), but neither had a race mask:
--      35185 'Speak to Archmage Modera at Socrethar's Rise'   - Alliance, no objectives
--      35186 'Speak to Bron Skyhorn for a ride to Shadowmoon' - Horde; Bron Skyhorn (79407, the Frostwall flight
--                                                                master) is only spawned in the Horde garrisons
--    so an Alliance player could take 35186 and never finish it. 35185 -> Alliance (18875469), 35186 -> Horde
--    (33555378), the two masks this DB uses for faction quests. A copy of 35186 already in an Alliance log can be
--    finished with .quest complete 35186 and handed to Archmage Modera.
--
-- Rollback: 2026_09_30_06_world_questgiver_spawn_npcflag_and_sargerei_faction_rollback.sql
UPDATE `creature` SET `npcflag` = `npcflag` | 2 WHERE `guid` IN (180692,10655758,10655774,10655778,279024,266028,10655773,10655777,10655780,68819,57986,10655779,10655775,117023,10539546,10566090,1410307,10528294,10125782,1431553,1433322,1431325,10125998,1452867,1433329,1433256,610111965,334832,334932,335155,10517950) AND `npcflag` <> 0 AND (`npcflag` & 2) = 0;

UPDATE `quest_template` SET `RequiredRaces` = 18875469 WHERE `Id` = 35185 AND `RequiredRaces` = 0;
UPDATE `quest_template` SET `RequiredRaces` = 33555378 WHERE `Id` = 35186 AND `RequiredRaces` = 0;
