# Garrison — four buildings + Shipyard (2026-10-28)

Request: Barracks, Gladiator's Sanctum, Gnomish Gearworks and Menagerie level 3 still unavailable; the Shipyard (pier)
does not work yet.

Branch `claude/garrison-buildings-shipyard`, based on `claude/compassionate-cannon-k3wisl` (the HFC / quest work of
2026-10-05). If that branch is not deployed yet, merging this one brings it too; otherwise cherry-pick only the commits
listed under "Commits".

Done without the server: no MySQL and no client data were available in this session, nothing was tested in game.
**Build:** the whole core was built on Linux with the project's own CMake files (GCC 13, Ninja, `USE_COREPCH` /
`USE_SCRIPTPCH` on, ACE 7.0 built from `dep/acelite`, MariaDB Connector/C): shared, game, collision, scripts and
worldserver compile and **worldserver links with 0 errors** (only bnetserver was left out: its CMake needs the Boost
libraries, not installed here). This is not MSVC: Windows-only code paths were not compiled and MSVC can still differ on
details, but every changed file went through a real compile and link. The world data checks were made against the
Hellscream world dump this database comes from (`drustcore/Draenor-Core` `sql/base/worldlive`, host `logon.hellscream.org`)
and the older Firestorm dump (`drustcore/WodCore-Reforged` `sql/base`).

## 1. The four buildings

| Building | Cause | Fix | File |
|---|---|---|---|
| All four | `BuildingManager` blueprint whitelist: Barracks had only level 1, Gladiator's Sanctum only level 1, Gnomish Gearworks / Goblin Workshop 1-2, Menagerie 1-2. Anything else got "Building not available yet" at the architect. | Barracks 2/3, Sanctum 2/3, Gearworks 3, Menagerie 3 added. They are auto-learned at login like the others. | `GarrisonBuildingManager.cpp` |
| Barracks 2/3, Sanctum 2/3, Gearworks 2/3, Menagerie 2/3 | `garrison_plot_content` has rows only for their level 1 (-26, -159, -162; none at all for the Menagerie), so after an upgrade the building had no NPC (Gearworks 2 already lost its workshop NPC). | `UpdatePlot`: an active building with no content rows uses the rows of the highest lower level of the same type. The NPC AI still gets the real building ID (level-specific code keeps working). Positions are the level 1 ones, so an NPC may stand a bit off on the bigger level 2/3 model; proper rows for the higher level can be added with `.garrison plot add` later (they take precedence). | `GarrisonMgr.cpp` |
| Menagerie | Prebuilt level 1 (plot 81) could never become active (no Finalize object, see the 2026-09-25 report), and was hidden from the client unless Battle Pet Roundup / Scrappin' was rewarded — both need Mark of Pet Mastery (116378) that nothing gives; Battle Pet Roundup has no quest giver. | Condition is now level 98 only; on entering the garrison the level 1 building is activated (like Mine / Herb Garden / Fishing Shack). Levels 2/3 are built at the architect and finalized with the normal Finalize object. | `GarrisonBuildingManager.hpp/.cpp`, `GarrisonSiteBase.cpp` |

Also fixed: the Gnomish Gearworks / Goblin Workshop daily invention pick never filtered anything (the loop skipped
every element), so the previous day's invention and the other faction's vehicle prototype (Mechano-Hog / Mekgineer's
Chopper) could come up; it now filters both (`Manager::ResetGarrisonWorkshopData`).

Not done: Barracks bodyguards (not implemented in the core at all), Menagerie pet tamer content (no data), Barracks
level 3 already gives +5 active followers.

## 2. Shipyard

What was missing / broken:

- **Unlock**: only spells 185915 / 186007 (`spell_garrison_shipyard`) create it. The 6.2 quest chain (Derailment …
  Ship Shape) is not in the world DB: the quest starter/ender rows exist (Solog Roark 91242/94429, Rolosh Wavechaser
  94789…) but the `quest_template` rows do not.
- **Naval missions** were skipped on purpose ("Ships NYI") and oil rewards were removed from every mission.
- **Fleet Command Table** opened the follower mission UI: the core sends follower type 0 in `SMSG_GARRISON_OPEN_MISSION_NPC`,
  and `UNIT_NPC_FLAG2_SHIPYARD_MISSION_NPC` has the shipment crafter value (0x20) while the table has npcflag2 64.
- **Ships could not be built**: no NPC had a ship work order, the shipment opcodes required being in the garrison map
  and on a building plot.
- **No spawns** on the shipyard maps 1473 (Alliance) / 1474 (Horde) in either dump.
- Bugs met on the way: `StartMission` refused every mission of a follower type allowed above its soft cap without
  answering the client; ship trait generation never found a candidate and `GenerateFollowerAbilities` looped forever on a
  rare / epic ship (world thread hang); a second ship of the same kind was refused; ships levelled instead of gaining
  quality; ships could only be decommissioned at or above the cap; `UpdatePlot` would spawn the shipyard plot object at
  the garrison map origin (plot 98 has no position).

What the core does now:

| Part | Behaviour | Files |
|---|---|---|
| Unlock | `Manager::CheckShipyardUnlock`: level 100 owner + level 3 garrison → shipyard (building 205, plot 98), free and built at once. Runs on garrison entry, garrison upgrade, owner level-up, and when walking into the shipyard area (Lunarfall 7760 / Frostwall 7765). Config `Garrison.Shipyard.AutoUnlock` (default 1). The spells still work. | `GarrisonMgr.cpp`, `GarrisonSiteBase.cpp`, `Player.cpp`, `World.h/.cpp`, `worldserver.conf.dist` |
| Starter kit | A new shipyard gives 2 ships (the first ships the faction can build) and 500 oil (currency 1101), then fills the naval missions. | `GarrisonMgr.cpp` |
| Ship list | At startup `ShipmentManager::InitShipyard` takes the CharShipment rows whose container has building type 9 (shipyard) and finds the ship each builds (column 2 or 7 as a GarrFollower ID, or a spell / result item with SPELL_EFFECT_ADD_GARRISON_FOLLOWER). Ship containers 103–121 (the ship container IDs already in `GarrisonScriptData.hpp`) are accepted too. CharShipment column 7 is now loaded (`DB2fmt.h`, `DB2Structure.h`). One log line per ship + a total. | `GarrisonShipmentManager.cpp/.hpp` |
| Building ships | Script `npc_ShipyardForeman_Garr` on Merreck Vonder 93822, Rolosh Wavechaser 94789, Yanas Seastrike 95002, Solog Roark 94429: gossip "Build a ship: <name>" per ship → work order UI (`SMSG_OPEN_SHIPMENT_NPC_FROM_GOSSIP` with the ship's CharShipmentContainer). Orders go on the shipyard plot, one after the other, up to the ship soft cap (ships owned + queued). The shipment spell is not cast for ships; the finished order becomes a ship follower (`Manager::UpdateShipyardWorkOrders`, every 2 s). | `GarrisonNPC.cpp/.hpp`, `GarrisonHandler.cpp`, `GarrisonMgr.cpp` |
| Naval missions | Own pool: 5–12 available (2 per ship), only missions the ship count can field, Alliance/Horde ship siege types filtered, oil rewards kept once the shipyard exists. Ships do not count in the follower mission pool, are not checked against follower level / item level, and fight at bias 0. | `GarrisonMgr.cpp` |
| Fleet Command Table | 94399 / 94398 recognised by entry. The UI is opened by SMSG 0x159A (named `SMSG_GARRISON_SET_MISSION_NPC` in this core, `SMSG_GARRISON_OPEN_MISSION_NPC` in WowPacketParser 6.2.3: guid + follower type) with type 2. Sent on mission hello and on the gossip option (menu 18536, icon 27). Without a shipyard it says so. Naval missions are flagged CanStartMission in the garrison info / add mission packets. Decommission accepted from the table. | `GarrisonHandler.cpp`, `GarrisonNPC.cpp`, `GarrisonMgr.cpp` |
| Shipyard NPCs | No dump has spawns on maps 1473 / 1474. At startup the core reads which creatures the world DB spawns there (log line `>> Garrison shipyard: N creature entries spawned in the shipyard maps …`). When the owner enters his shipyard, the Fleet Command Table (94399) and the faction foreman (Merreck Vonder 93822 / Rolosh Wavechaser 94789) that the DB does not spawn are summoned at **approximate** positions: the beach of the shipyard area where the zone intro NPCs stand (Alliance 2298, 455 / Horde 5538, 5009 — Khadgar's spot), Z from the map. Config `Garrison.Shipyard.AutoSpawnNPCs` (default 1). `.shipyard spawn` saves exact positions (section 4) and stops the summons. | `GarrisonSiteBase.cpp/.hpp`, `GarrisonAllianceShipyard.cpp`, `GarrisonHordeShipyard.cpp`, `GarrisonShipmentManager.cpp/.hpp` |
| Shipyard level 2 | Data driven: if the client's GarrBuilding has a shipyard row (type 9) one level higher, the foreman offers "Upgrade the shipyard to level N" (its gold / resource cost, confirmation box). The upgrade replaces building 205 on plot 98, keeps ships and orders; the ship soft cap follows the building's BonusAmount. The startup log lists the shipyard rows (`>> Garrison shipyard: building … level …`): with only level 1 there, the option never shows. | `GarrisonMgr.cpp/.hpp`, `GarrisonNPC.cpp`, `GarrisonShipmentManager.cpp` |
| Ship loss | Config `Garrison.Shipyard.ShipLossChance` (0–100, default **0** = off): chance per ship of a failed naval mission to be lost. Removed 15 s after the mission result (not during the mission complete dialog), client told with SMSG_GARRISON_REMOVE_FOLLOWER_RESULT Destroyed = 1, chat line "Your ship … was lost". | `GarrisonMgr.cpp`, `World.h/.cpp`, `worldserver.conf.dist` |
| GM | `.shipyard info` (state, ships, queue, free docks, naval missions, oil, ship list), `.shipyard create`, `.shipyard finish` (deliver queued ships now), `.shipyard missions` (refill naval missions), `.shipyard upgrade` (next level free), `.shipyard spawn [all\|table\|foreman] [force]`. Help texts: `2026_10_28_01_world_garrison_shipyard_commands.sql`. | `cs_garrison.cpp` |

Not done, no data for it in any source available here: the unlock quest chain (`quest_template` rows missing —
`Garrison.Shipyard.AutoUnlock` replaces it), the naval equipment vendors' items (93812 / 94801 have no `npc_vendor`
rows, and the oil prices are not in the hotfix DB), the Horde shipyard terrain swaps (only Alliance has IDs in the core).

## 3. Deploy

1. Backup (worldserver stopped):
   ```sql
   SELECT entry, npcflag, npcflag2, unit_flags, gossip_menu_id, minlevel, maxlevel, ScriptName
     FROM creature_template WHERE entry IN (94399, 93822, 94789, 95002, 94429);
   SELECT * FROM gossip_menu WHERE entry = 18536;
   SELECT * FROM gossip_menu_option WHERE menu_id = 18536;
   ```
   ```sql
   SELECT * FROM command WHERE name LIKE 'shipyard%';
   ```
2. Build the worldserver (no new source files, CMake does not need to run again).
3. World DB, in this order (each has a `…_rollback.sql`):
   - `sql/update/world/2026_10_28_00_world_garrison_shipyard.sql`
   - `sql/update/world/2026_10_28_01_world_garrison_shipyard_commands.sql`
4. Optional, worldserver.conf (the defaults apply when the lines are missing — new options are in
   `worldserver.conf.dist`, GARRISON section):
   - `Garrison.Shipyard.AutoUnlock = 1`
   - `Garrison.Shipyard.AutoSpawnNPCs = 1`
   - `Garrison.Shipyard.ShipLossChance = 0`
5. Start, then check the log:
   - `Garrison shipyard: CharShipment N -> ship follower M "<name>" (from …)` lines and
     `>> Garrison shipyard: X ship shipments usable out of Y in shipyard containers`.
     **If X is 0**, ships can not be built and no starter ships are given — send me those lines and the
     `… builds no ship follower I can find` errors.
   - `>> Garrison shipyard: N naval missions and M ship followers in the DB2 files` (both should be well above 0).
   - No `script not found` for `npc_FleetCommandTable` / `npc_ShipyardForeman_Garr`.
   - `>> Garrison shipyard: building 205 level 1 …` (and a level 2 line if the client data has one).
   - `>> Garrison shipyard: N creature entries spawned in the shipyard maps by the world DB - Fleet Command Table A no / H no …`

## 4. Shipyard NPCs: approximate, then exact (once, in game)

Neither dump has creatures on maps 1473/1474, so with `Garrison.Shipyard.AutoSpawnNPCs = 1` the table and the foreman
are summoned on the shipyard beach when the owner arrives. The spot is a guess; to place them exactly, once per faction:

1. Level 100 GM with a level 3 garrison, walk to the shipyard (Alliance: shore north of Lunarfall; Horde: Frostwall
   Shipyard, the beach about 500 yards from Frostwall where Thrall / Drek'Thar stand). The shipyard is granted on the way (or `.shipyard create`); `.gps` must show map 1473 / 1474.
2. Stand where the Fleet Command Table should be, facing the way it should face: `.shipyard spawn`
   — table at your feet, foreman 3 yards to your right (`.shipyard spawn table` / `.shipyard spawn foreman` place one;
   for the foreman alone, stand where he should be).
3. The summoned copies disappear, the new ones are saved in the world DB (spawnMask 2, what the shipyard instances
   load) and every player's shipyard of that faction gets them; no more summons for that faction.
4. Moving one later: `.npc delete` it and `.shipyard spawn …` again (an existing spawn blocks the command, `force` adds
   a second one anyway).

The log line `Garrison shipyard spawn: creature … position …` has the coordinates — send them and they go into an SQL
file in the repo. Optional, by hand: the naval vendors (no items yet) `.npc add 93812` (Alliance) / `.npc add 94801` (Horde).

## 5. In-game test

| # | Test | Expected |
|---|---|---|
| 1 | Architect, level 3 garrison: Barracks, Gladiator's Sanctum, Gnomish Gearworks / Goblin Workshop — every level; upgrade one to 2 and 3 | Purchasable, built, Finalize; the building NPCs are there after each upgrade |
| 2 | Menagerie, level 3 garrison, character ≥ 98: enter the garrison | Menagerie active; levels 2 and 3 can be bought and finalized |
| 3 | Level 100 character with a level 3 garrison enters the garrison | Shipyard created, 2 ships in the follower list (ships tab), 500 oil |
| 4 | `.shipyard info` | yes, 2 ships, naval missions > 0, a ship list for your faction |
| 5 | Fleet Command Table | Shipyard mission UI, naval missions listed, start one with the 2 ships |
| 6 | `.garrison mission completeall` (or wait), then complete at the table | Result, rewards (oil), ships gain XP |
| 7 | Ship builder: "Build a ship: …" | Work order UI; ordering takes the oil / reagents; `.shipyard finish` → new ship within 2 s |
| 8 | Rare / epic ship (quality roll or XP) | No freeze; the ship gets an extra ability |
| 9 | Normal follower missions | Unchanged (same number offered as before) |
| 10 | Enter the shipyard without DB spawns | Table + foreman summoned on the beach; `.shipyard spawn` replaces them for good |
| 11 | Foreman, if the log lists a level 2 shipyard row | "Upgrade the shipyard to level 2" with its cost; after it `.shipyard info` says level 2, more free docks |
| 12 | `Garrison.Shipyard.ShipLossChance = 100`, fail a naval mission (`.garrison mission completeall` until one fails) | 15 s later the ships of that mission are gone, chat line; set back to 0 |

## Commits

- `f3d23f7` Garrison: make Barracks, Gladiator's Sanctum, Gnomish Gearworks and Menagerie buildable at every level
- `0dfa937` Garrison shipyard: unlock, naval missions, ship construction and fleet table
- `38f2c05` Garrison shipyard: Yanas Seastrike and Solog Roark build ships too
- `91ca29e` Garrison shipyard: open the shipyard UI with SMSG 0x159A only, ship container in the work order packet
- `0654c41` Shipyard: ships without creature IDs count for both factions; log naval mission / ship counts at startup
- `d0a7825` Garrison workshop: the daily invention pick now filters yesterday's invention and the other faction's vehicle
- `5c9cc57` Shipyard: also accept the known ship shipment containers (103-121), ordinary shipments first
- `c85858a` Garrison shipyard: NPC summons, .shipyard spawn/upgrade, shipyard level 2, optional ship loss
