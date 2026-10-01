# Garrison — client crash, Durotan flood, quest windows (2026-09-25)

Report (6 screenshots, Fjks, Horde, Frostwall): the client crashes on login at the garrison; FPS drops and
many identical NPCs at Durotan's fire; Gunpowder Plot shows "Complete Quest" but stays at 0/1 keg;
Gazlowe "You need to be closer"; minimap shows no target for a quest.

## Crash analysis (ERROR #132 ACCESS_VIOLATION, 4 reports: Sep 22 ×2, Sep 25 ×2)

- All four have the same stack (Wow-64-Patched-Offline.exe RVAs 0x1995C ← 0x47F6C6 ← 0x47FBE3 ← 0x47FF9B ← 0x3CDB32 ← 0x39DE99),
  2–5 s after entering the world at Frostwall. Disassembly (VS2022 dumpbin, function bounds from .pdata):
  - 0x395800 is the packet dispatcher; 0x400640/0x3F4580 read SMSG_UPDATE_OBJECT (NumObjUpdates, MapID, destroy/out-of-range
    GUIDs, data size, then the data in place). If the declared data size is larger than what the packet holds, the in-place
    pointer stays NULL but the size is kept.
  - 0x47F650 reads the update type byte of each block through 0x19930 (CDataStore::GetUInt8): bounds pass, buffer NULL → read of address 0.
- So the client received a truncated update packet. The encrypted server header (`ServerPktHeader`) holds the size in 19 bits
  (`size << 13 | opcode`), max 524 287 bytes. The server's SMSG_UPDATE_OBJECT dump (debug code in `WorldSocket::SendPacket`) shows
  the packets sent right before each crash: **716 545 and 684 411 bytes (Sep 25), 628 451 and 622 322 (Sep 22)**, all map 1152,
  2465 / 2355 / 2166 / 2145 objects. A 507 265-byte packet (1752 objects) on Sep 22 did not crash, consistent with the limit.
- Normal garrison login: ~156 objects. Decoding the GUIDs of the single-object creates between the last normal login and the crash
  (`crash_analysis/uo_parse.py`, `uo_range.py`, `uo_seq.py`; `pe_funcs.py` maps crash addresses to functions): **Durotan 76557 created 1024 times**, never destroyed.

## Causes and fixes

| ID | Cause | Evidence | Fix | File |
|---|---|---|---|---|
| **G12** | Thrall 74808 SmartAI: out-of-combat LOS ≤ 10 yd, no cooldown → invoker casts 154500 Summon Durotan (SpellEffect.dbc effect 28 misc 76557). Meant for "Rally the Frostwolves" (34380) at Wor'gol, but the garrison Thralls (maps 1152/1153/1330) share the entry. Live had no condition on it, so every movement update near the garrison Thrall added a Durotan (screenshot 4: Durotans stacked at the fire). | uwow **and** the LegionCore dump (MCP source) both gate it: CONDITION_QUEST_COMPLETE 34380, and negated CONDITION_NEAR_CREATURE 76557 100 yd | The same two conditions (SmartAI event conditions, SourceGroup 1 = event 0). Fjks/Zed never took 34380, so it can no longer fire for them in the garrison; at Wor'gol at most one Durotan exists. | `2026_09_25_00` |
| **C1** | One visibility update carries everything in view in one packet, with no size limit | the four crash reports + packet sizes above | `UpdateData` records each block's end; new `BuildPackets()` splits into packets of at most 256 KB of block data (out-of-range GUIDs in the first one). `VisibleNotifier::SendToSelf` (login, teleport, visibility) uses it. Packets are byte-for-byte the same as before when they fit. | `UpdateData.h/.cpp`, `GridNotifiers.cpp` |
| **C2** | Any other oversize packet would still desync the stream | header layout in `ServerPktHeader` | `WorldSocket::SendPacket` logs an error and drops an encrypted packet over 524 287 bytes instead of sending a truncated one. | `WorldSocket.cpp` |
| **G13** | Follow-up report (screenshot: Barracks building missing at Frostwall, "sometimes it comes back after a relog"). "Back to Work" (34375) had RewardSpellCast 55857 "Phase Shift 1: Frost Giants" (SPELL_AURA_PHASE, phase 2), so every character that turned it in kept a permanent phase-2 aura (5 characters: 19, 20, 71, 72, 73). Plot buildings and their NPCs are summoned with the player's phase at that moment; entering through UpdateArea (login / walking in) `Manager::OnPlayerEnter` spawns them in phase 2 and then sets the garrison mask (bit 1), and the next visibility update removes them. | Dump (`crash_analysis/barracks_scan.py`, `seq_window.py`): the 20 Barracks objects are created and put on the out-of-range list 19 packets later in every session after the quest was turned in (07:18:00, 07:18:25, 07:56), and kept in every earlier session. References: uwow RewardSpell 0, world 0, MCP local_wod_export reward_spell 0. 55857 has no other source (spell_area, SmartAI, addons, scripts). | Quest spell removed; the saved aura (and its effect row) removed from the characters that turned the quest in. No other saved aura on any character is a phase aura. The same spell on Kezan quests 14070 / 14078 / 24520 (Cataclysm) is left alone. | `2026_09_25_01` (world), `characters/2026_09_25_00` |
| **G14** | Follow-up report (screenshot: "Taking the Fight to Nagrand" — the flight master should fly you to Nagrand). Bron Skyhorn 79407 had gossip_menu_id 0 and menu 42010 had no options, so clicking him only opened the flight map; his SmartAI rules for options 2 (Ashran) and 3 (Nagrand) were already in live but could never fire. | uwow and the LegionCore dump agree: gossip_menu_id 42010, six options, eight option conditions, taxi spells (164317 = kill credit 81563 + taxi path 4270). The quest's objective is optional + hidden (flags 28), so it is complete on accept and the option (condition 28) shows at once. | gossip_menu_id 42010; options 0 (flight map), 1 Talador, 2 Ashran, 3 Nagrand with their conditions; Talador rule added as id 4 (live's id 0 is a gossip-hello kill credit for 35186 / 36706 and stays). Not ported: 4 Spires of Arak (no action in either reference) and 5 Iron Docks (quest 38568 not in live). | `2026_09_25_02` |
| **G15** | Screenshot: Rokhan shows a yellow "?" but his window has no quest. `WorldSession::getDialogStatus` gave the turn-in "?" for any auto-complete quest the NPC ends that the player *could take*, even when the NPC does not start it; `PrepareQuestMenu` only lists ended quests that are in the log. Here: 35537 "News from Spires of Arak" (flag 0x100000), started by Shadow Hunter Kajassa in Talador, ended by Rokhan. | uwow + MCP local_wod_export: starter 79627 Kajassa, ender 78487 Rokhan (data correct) | The auto-complete branch now also requires that this questgiver starts the quest. Quests the player has (complete / incomplete) are unchanged. | `QuestHandler.cpp` |
| **G16** | Screenshot: "Building for Professions" 0/1. The objective (criteria 42282 Horde / 37435 Alliance) was credited only in the level 1 site scripts' `OnBuildingActivated`; at garrison level 2 / 3 (Fjks: level 2) building a profession building never completed it. The map marker: no POI in any source (unchanged). | GarrisonHordeLevel1 / AllianceLevel1 | Same credit block in HordeLevel2/3 and AllianceLevel2/3 (building types 16-23 = the eight profession buildings). | 4 site scripts |
| **G17** | Screenshot: "My Very Own Fortress" 0/2000 Garrison resources gathered. Objective types 16 and 17 had no code at all: 16 never showed the owned amount, 17 ("We Require More Resources" 50 resources, "Battle in Ashran" artifact fragments) could never complete. | TrinityCore 6.x semantics: 16 = have currency, 17 = obtain currency after accepting | `Player::UpdateCurrencyQuestObjectives`, called from `ModifyCurrency` and on accept. 17 counts gains; 16 follows the owned amount but never goes down (the tier 3 quests using it are completed by the upgrade, which spends the resources; a strict "have at turn-in" would break that). | `Player.cpp/.h` |
| **G18** | Screenshot: Architect "Requires: Level 100 and the quest My Very Own Fortress" in red. Fjks's 36614 had been completed without the upgrade (60 resources; with G17 missing only a forced completion could do that) and turned in; `CanUpgrade` needs the quest in the log and the upgrade completes it, so the upgrade was blocked for good. | characters DB, `GarrisonHordeLevel2.cpp` | 36614 put back in Fjks's log (character-specific). Upgrade: 2000 resources + 5000 gold at the Architect's table. | `characters/2026_09_25_01` |
| **G19** | Screenshot: Bron Skyhorn "I need of flight to the border of Nagrand." -> "You are too far away from the taxi stand!". 6.x quest flight paths (4270 Nagrand, 4263 Talador, 4600 Ashran) have the same TaxiNodes entry as From and To, placed at the destination (node 1466 is in Nagrand, ~3400 yd away); `Player::ActivateTaxiPathTo` compared the player with that node. | TaxiPath.db2 (4270: 1466 -> 1466), TaxiPathNode.db2 (4270 waypoint 0 = 5575.8, 4563.5, 137.9 = Bron's spot; last = node 1466) | For spell-cast paths whose source and destination node are the same, the start check uses the path's first waypoint. Taxi-master flights are unchanged. | `Player.cpp` |
| **G20** | Screenshot at Farseer's Rock: "Drek'Thar / Draka are not here" (quest 32979). Draka 72230, Farseer Drek'Thar 74253 and the Flaming Goren 74352 are spawned (2026-09-08 migrations) at the spot uwow's sniffed POI gives (6584, 4014), 27 yd north of where Fjks stood (the "?" on the minimap). But the Goren (faction 2102) is hostile to Draka (2263) and 16 yd from her: every Goren respawn they fight, Draka leaves her spot / is in combat, and the Goren (kill objective of 32980) is killed by Draka. | FactionTemplate.dbc, uwow quest_poi_points 32979/32980, starters/enders same as uwow | Goren spawn row gets UNIT_FLAG_IMMUNE_TO_NPC (fights players only). The 32979 objective is type 3 (talk to Draka) in live, credited by `TalkedToCreature`; uwow and the MCP dump have type 0 with no credit source, so live's type is kept. | `2026_09_25_03` |
| **G21** | Follow-up screenshot at Farseer's Rock: "still no NPC there". G20's spawns kept the Z of 2026-09-08 (92.7, copied from two creatures ~134 yd away on the plain). The quest POI lies on the steep east face of the rock mound: terrain at Draka (6584, 4014) = 99.72, at Drek'Thar (6579, 4010) = 101.51, so both stood 7.0 / 8.8 yd **inside the rock** (invisible, not clickable). Neither POI spot has a navmesh polygon (too steep). | Terrain from the server's own `.map` files (GridMap math, `heights/terrain_height.py`; checked against Fjks's saved position, exact) and the `.mmtile` navmesh (`heights/navmesh_height.py`, terrain + WMO/M2, within 0.2-0.6 yd of known standing points). No spawn in live, uwow, world, tw_world or the LegionCore dump. The in-game `.npc add` of these two entries on 2026-09-08/09 (worldserver_console_pg31/pg35/furyfrostfire/shadowgiants logs; never saved, phaseMask 4294967295 out of range) records where a character stood on the rock, and the server computed area **6871 Farseer's Rock** there (rows said 6774 The Cracking Plains). | Draka -> (6581.05, 4017.96, 106.366), Drek'Thar -> (6578.51, 4013.40, 107.902), orientation as recorded, areaId 6871: top of the rock, 4.9 / 4.7 yd from the 32979 / 32980 turn-in POIs, the nearest walkable gentle spots (`heights/nearest.py`). Goren unchanged (on the ground, +0.12). | `2026_09_25_04` |
| **Q1** | Screenshot 1: Hansel shows the **reward** window for The Gunpowder Plot at 0/1 keg; "Complete Quest" is then refused (`HACK ALERT … has no right to do it` ×2 in Server.log). `PlayerMenu::SendQuestGiverRequestItems` skipped to the reward window whenever the quest has no progress text, complete or not (code from the original import). | Server.log, GossipDef.cpp | Without progress text, the reward window is only sent when the quest can be completed; otherwise the normal progress window (items needed, Continue disabled). | `GossipDef.cpp` |

## Checked, no change

- **Gunpowder Plot data**: keg GO 231119 is spawned (4325, -2185, all phases, quest loot 112323 at -100 %), plunger 231066 and
  its script work off the keg objective. Fjks never had the keg (no item 112323 on any character). The quest is optional:
  Fjks's Horde chain continued (Ga'nar → Top of the Tank → A Taste of Iron → The Home Stretch, all rewarded), nothing
  requires 34987 for Horde. Fjks can abandon it.
- **Gazlowe "You need to be closer"** (screenshot 2): the server never sends this text for quest givers (it silently ignores
  out-of-range requests); it is the client's own range check. Gazlowe 78466 on 1116 (5629, 4526) matches uwow. Both quests in
  that screenshot (34402 Of Wolves and Warriors, auto-submit; 34375 Back to Work) are now rewarded for Fjks.
- **Minimap / quest POI** (screenshot 3): Server.log POI debug lists only 37669 "Building for Professions" without POI. Neither
  live, uwow, world nor the LegionCore dump has a POI for 37669 (or its Alliance twin 36100), so none was added. The POIs of
  Fjks's other quests match uwow blob for blob.
- **Wor'gol Durotan scene** (1116): its action list 7655700, creature_text and waypoint path 76557 are missing in live
  (startup warnings); uwow has them, but the texts only in Russian. Not ported.

### Follow-up screenshots (2026-09-25, round 3) - checked, no change

- **"You are too far away." at a building site**: the site is Fjks's Fishing Shack (plot 67, construction done 08:40, not active).
  Prebuilt Level 1 buildings (Mine, Herb Garden, Fishing Shack) are not activated with a Finalize object but by their quest:
  Fishing Shack = Mak'jin "Looking For Help" (34758) -> Mokugg "Icespine Stingers" (36141) -> "Proving Your Worth" (36131) ->
  "Anglin' In Our Garrison" (36132), whose turn-in activates it (`HFishingHut.cpp`). The Finalize position for it (9.4 yd in front
  of the plot) is sane. The message is the client's range check on the inactive shack.
- **Pets Versus Pests (36469 Horde / 36423 Alliance)**: not completable. The three pests (Carrotus Maximus 85420/89129, Gorefu
  85463/89130, Gnawface 85419/89131) have no spawn in live, uwow, the LegionCore dump or the MCP sources, and the core never credits
  objective type 12 (defeat a battle pet); only type 11 (`PetBattle.cpp`). Needs a decision (not implemented).
- **"We Require More Resources" (34844)**: no quest giver anywhere and live has no ender (uwow: Gazlowe); nothing requires it
  (Build Your Barracks needs 34822) and no character ever had it. Unchanged.

- **Round 4**: the garrison is level 3 now (tier 3 upgrade done). Plots 18/19/20/24/25 (Enchanter's Study, Alchemy Lab, Salvage Yard, Stables, Lumber Mill) were placed at 09:32 with the normal 1 h build time (Finalize after 10:32). The Pet Menagerie (building 42, plot 81, placed 08:30 while the garrison was level 2 - GM blueprint override) can never become active: as a prebuilt type it gets no Finalize object and, unlike Mine / Herb Garden / Fishing Shack, no quest activates it; its unlock quest Scrappin' needs Mark of Pet Mastery (116378), which nothing gives outside "Mastering the Menagerie". Pet battle / Menagerie content needs a decision (not implemented).

## Backups and rollback

`00_git_state.txt`; `src_backup/*.before_fix` (UpdateData.h/.cpp, GridNotifiers.cpp, WorldSocket.cpp, GossipDef.cpp) with
`sha1_before_fix.txt`; `db_backup/conditions_thrall_74808.sql` (empty: no rows before), `db_backup/smart_scripts_thrall_durotan.sql`,
`db_backup/quest_template_34375.sql`, `db_backup/character_aura_55857.sql`, `db_backup/character_aura_effect_55857.sql`,
`db_backup/creature_template_79407.sql`, `db_backup/smart_scripts_79407.sql` (menu 42010 options / conditions: empty before),
`db_backup/fjks_rewarded_36614.sql`, `db_backup/fjks_queststatus.sql`, `db_backup/creature_farseers_rock.sql`, `db_backup/creature_farseers_rock_before_z.sql`; `src_backup/QuestHandler.cpp`, `Player.cpp/.h`,
`GarrisonHordeLevel2/3.cpp`, `GarrisonAllianceLevel2/3.cpp` `.before_fix`, `Player.cpp.before_taxi`.
Rollback: `2026_09_25_00/01/02/03/04_…_rollback.sql` (world), `characters/2026_09_25_00/01_…_rollback.sql`
(worldserver stopped), restore the five source files, rebuild.

## Tests

| Test | Result |
|---|---|
| Build (`build_worldserver.log`, `build_worldserver_2.log`) | EXIT=0 both; no warning in the changed files |
| Server start (`build/bin/RelWithDebInfo/worldserver_console_crashfix.log`) | "World initialized in 0 minutes 32 seconds"; conditions 9127 → 9129; same 80 597 error-type lines as the previous start (same regex) |
| Round 3 build (`build_worldserver_3.log`, `build_worldserver_4.log`) | EXIT=0; no warning on the new lines |
| Round 3 server start (`worldserver_console_garrison_round3.log`) | "World initialized in 1 minutes 23 seconds"; conditions 9129 -> 9134, gossip_menu_option 6379 -> 6383 (G14); same 80 597 error-type lines |
| Round 4 build + start (`build_worldserver_5.log`, `worldserver_console_taxifix.log`) | EXIT=0, no warning on the new lines; "World initialized in 1 minutes 2 seconds"; same 80 597 error-type lines |
| `reaudit_fix_items.py` | **20/20 PASS** (`reaudit_fix_items_result.txt`; G21 recomputes the terrain height under the three Farseer's Rock spawns) |
| G21 (DB only) | applied with the worldserver stopped; no build needed; server start not re-run for it |
| In game | not done. After a restart (clears the ~2400 Durotans held in memory): log in at Frostwall, no crash; one Durotan at most near Thrall; talking to a giver of an unfinished quest shows the progress window; the Barracks (and any other building) stays after logging in inside the garrison; Bron Skyhorn shows "I need of flight to the border of Nagrand." while Taking the Fight to Nagrand is in the log and flies there |
