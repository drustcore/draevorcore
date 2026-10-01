# Garrison Quest Chains — Audit + Automatic Fix Pass (2026-09-24)

Pipeline: **AUDIT → VERIFY → BACK UP → FIX → COMPILE → TEST → RE-AUDIT**, same method as the
Tanaan pass (`tools/tanaan_audit/fix_2026_09_23/FIX_REPORT.md`).

## 1. Scope

| Tier | What | How it was selected |
|---|---|---|
| A — full audit + flow simulation | Horde Frostwall and Alliance Lunarfall establishment chains: Tanaan hand-off (33868 / 34575) → Establish Your Garrison (34378 / 34586) → barracks / army / mission tutorial → Bigger is Better (36567 / 36592) → My Very Own Fortress / Castle (36614 / 36615), plus the Frostfire quests linked into the chain (Den of Wolves → Bladespire) | connected component of quest links in the live DB, starting from those quests (44 quests) |
| B — data integrity | every quest the garrison scripts reference by ID: building quests, first work orders, Founded Garrison | `GarrisonScriptData.hpp` `Quests` enum + `GarrisonMgrConstants.hpp` `BaseQuests` (61 more) |
| Out of scope | level-100 Garrison Campaign (-401), invasions, dailies, other WoD zones | noted where relevant |

## 2. Sources

| Short name | Source |
|---|---|
| LIVE | `draenorcore_world` @127.0.0.1:3307 — what the server loads (read with SELECT; changed only through the SQL files below) |
| MCP | wow-knowledge MCP / `wowhead_wod_export` (= LegionCore 2020 dump) |
| uwow, world | two further reference world DBs on the same MySQL server (Legion-era) |
| DBC | `build/bin/RelWithDebInfo/data/dbc/SpellEffect.dbc`, `Lock.dbc` (the files the server loads) |
| SRC | `src/server/scripts/Draenor/Garrison/**`, `frostfire_ridge.cpp`, `draenor_shadowmoon_valley.cpp`, `game/Maps/PhaseMgr.cpp`, `game/Entities/Player/Player.cpp`, `game/Handlers/QuestHandler.cpp` |

A single-reference difference was never enough to change data: uwow/world are Legion-era (e.g.
their Horde "Bigger is Better" prerequisite is a Legion quest). Every applied change is backed by
both reference DBs, or by the server's own load log or source code.

## 3. Backups and rollback

- `00_git_state.txt`: branch `master` @ `462f837` plus the uncommitted working tree (includes the
  Tanaan pass). `src_backup/working_tree_uncommitted_before_fix.patch`.
- `src_backup/*.before_fix`: pre-fix copies of `draenor_shadowmoon_valley.cpp`, `GarrisonNPC.cpp`
  and `frostfire_ridge.cpp` (the last one is identical to HEAD, since it had no local changes).
- `db_backup/*.sql`: every touched row as `REPLACE INTO` (phase_definitions 6719/6720, the 36
  quest_template rows, the objectives, the 20 Tree Marking spawns, the Master Surveyor spawn,
  starters, the phase conditions).
- Rollback: run the `_rollback.sql` files in reverse order (`_06` … `_00`; G10 is `2026_09_24_16`, G11 `2026_09_24_19`), restore
  `src_backup/*.before_fix`, rebuild.

## 4. Findings and what was done

| ID | Finding | Evidence | Action | File |
|---|---|---|---|---|
| **G1** | The 116 `phase_definitions` rows for Shadowmoon (6719) and Frostfire (6720) can never add a phase (phasemask, phaseId and terrainswapmap are all 0). They were imported from uwow (`2026_09_17_17`), which phases by `phaseId`, a column the import dropped. They only reset the player's mask to 1 whenever PhaseMgr recalculates. That wipes the hand-written Alliance intro phasing (`playerScript_shadowmoon_phase_handler`), which Maraad/Yrel (phase 4) and Baros (phase 8) depend on, and the garrison portal phases. | LIVE + uwow + `PhaseMgr.cpp` `Recalculate` / `GetPhaseMaskForSpawn`; same conflict fixed for Tanaan by `2026_09_20_00` | rows deleted (conditions kept, they are inert without a definition) | `2026_09_24_00` |
| **G2** | "Back to Work" (34375, Horde) had no objective and completed on accept. Its objective row 272601 existed with `QuestID=0`. The server logged *"Quest Objective 272601 has non existant Quest Id 0! Skipping."* on every start. 19 of the 20 Tree Markings it needs were in phase 2, which nothing grants. | uwow + world: 272601 belongs to 34375; goober credit in `GameObject.cpp`; lock 1691 = plain open | objective re-attached; the 19 trees moved to the always-visible mask (no duplicates exist) | `2026_09_24_01` |
| **G3** | "Armed and Dangerous" (33344, Horde) had no objective and completed on accept. The server logged *"Quest Objective locale Id 10 has invalid Quest Objective 271265"*, so the row had existed. | uwow + world: 271265, NPC 76238 ×10; live credit path: spellclick 154485 + SmartAI on 76238/76547 | objective re-inserted | `2026_09_24_02` |
| **G4** | 35 faction-specific garrison quests were open to every race. Example: Alliance players could take Horde "What We Got" from Gazlowe on the open-world Frostwall site, and the Horde level-2/3 upgrade quests chain off it. | uwow and world agree on the faction of every one of them | Horde / Alliance masks set (30 H, 5 A). Excluded: Fish Fight (both factions per the core's enum) and Founded Garrison (the references disagree with the core) | `2026_09_24_03` |
| **G5** | Alliance "My Very Own Castle" 36615 MinLevel 92 (Horde 36614 and both references: 100). Alliance "Bigger is Better" 36592 MinLevel 92 (Horde and both references: 90). Horde "Ashran Appearance" 36706 MinLevel 0 (references 90). "What We Got" 34824 had no prerequisite, so it and "Bigger is Better" were available before the garrison existed. | uwow + world; faction parity | levels aligned; 34824 now requires 34378 (uwow) | `2026_09_24_04` |
| **G6** | Alliance "Building for Professions" (36100) could not be obtained: no starter and no script grants it. The Horde equivalent has a starter. | uwow, world and MCP: starter 77209 Baros Alexston | starter added | `2026_09_24_05` |
| **G7** | The Horde **Master Surveyor** (GO 233664), the object that completes "Establish Your Garrison" and creates the garrison, was in phase 2 and never visible. The Horde only got a garrison through the "Garrison Ford" workaround. | uwow: visible in the construction phases 3324–3887 | spawn made visible; script `go_frostridge_master_surveyor` gated to Horde + 34378 in progress (the same rule as the Alliance Baros gossip condition) | `2026_09_24_06`, `frostfire_ridge.cpp` |
| **G8** | The "Garrison Ford" workaround NPC (Frostwall) created a garrison and **force-completed Establish Your Garrison for anyone**, with no quest, faction or chain requirement, so the whole Frostfire intro could be skipped. Its Horde credit also used the wrong objective type (NPC instead of GO; hidden by the forced completion). | `GarrisonNPC.cpp` | offered only to players who reached their faction's Establish quest (in progress, done, or turned in without a garrison, so it still works as a recovery path); objective type fixed | `GarrisonNPC.cpp` |
| **G9** | `draenor_shadowmoon_valley.cpp` Eventide Landing: `status == INCOMPLETE \|\| QUEST_STATUS_COMPLETE` is always true, and `SetPhaseMask(4)` replaced the whole mask. Every player entering Eventide Landing lost the base phase and the Lunarfall bits (1/8/16/32) until their next quest event. | SRC | real condition; phase 4 is **added** only while Pale Moonlight / Ship Salvage is active | `draenor_shadowmoon_valley.cpp` |
| **G10** | Reported in game: a Horde player with a **level 1** garrison (only a Barracks) took "Things Are Not Goren Our Way" (35154) from Gorsol at the boarded mine entrance and could not get in ("You need to be closer to interact with that target"). A level 1 garrison has no mine: GarrSiteLevelPlotInst.db2 has the Mine plot (instance 59) only at site levels 444/445 (level 2) and 6/259 (level 3). Gorsol 81688 (map 1152) and Timothy Leens 77730 (map 1158) are always visible on the level 1 maps, and their scripts offered the quest to anyone, without CanTakeQuest. | client DB2 + `HFrostwallMines.cpp` / `ALunarfallExcavation.cpp` + ConditionMgr (CONDITION_HAS_GARRISON_LEVEL 40 = level >= value) | 35154 / 34192 require garrison level 2; both foremen offer the quest only when CanTakeQuest passes (otherwise plain gossip). Players who already hold the quest can finish it once the garrison reaches level 2 (the core then places the mine automatically, Manager::InitDataForLevel prebuilt buildings), or abandon it. | `2026_09_24_16`, `HFrostwallMines.cpp`, `ALunarfallExcavation.cpp` |
| **G11** | Same problem for the Pet Menagerie: it exists only at garrison level 3 (plot instance 81 at site levels 6/259), where the core places it automatically, but Scrappin' (36662, Serr'ah 79858) and Battle Pet Roundup (36483, Lio 85418) were offered on the level 2 maps too. 36483 also had no starter row (uwow + world: 85418). Herb Garden and Fishing Shack exist from level 2 and their givers only exist where the building does, so they are unchanged. | GarrPlotBuilding + GarrSiteLevelPlotInst, uwow, world | both quests require garrison level 3; starter 85418 → 36483 added | `2026_09_24_19` |

### Checked and left unchanged

- **Alliance garrison creation is correct.** Baros 79243 gossip (condition: 34586 taken) casts 161031, which triggers 160121 (teleport), 156020 (CREATE_GARRISON + Founded Garrison 36797) and 161033 (credit 79757). Traced in `SpellEffect.dbc`.
- **33527 "Last Steps"**: two objectives have no credit source, but the quest was made auto-complete at your request (`2026_09_13_04`). Kept.
- **Phase-2 construction-site spawns in Frostwall (71 NPCs, 21 GOs)**: 50 of the NPCs have an always-visible copy within 15 yards (a newer spawn set). Granting phase 2 would duplicate them, so only the objects without a copy and needed by quests were made visible (G2, G7).
- **34692 "Delegating on Draenor"** is auto-complete (Method 0; references: 2). Its objective is mission criteria 36180, which cannot be verified without playing. Switching it could block the Alliance chain, so it is left for an in-game test. The Horde counterpart 34775 is not auto-complete and has been rewarded by 2 characters, so mission criteria do work in principle.
- **"Tricks of the Trade"**: the garrison spawns trader 87212 / 87112, which are the registered starter/ender; the other 10 trader entries in the references are not spawned.
- **Barn quests (36271/36345)**: live replaced a criteria objective with an NPC credit, and `ABarn.cpp`/`HBarn.cpp` give exactly that credit. Consistent.
- **Unobtainable leftovers**: 34376 "Ore Not to Be", 34377 "The Portal Home", 34844 "We Require More Resources", 36079 "A Hero's Welcome" have no starter. Harmless.
- **Other WoD zones (6662, 6721, 6722, 6755)** have the same inert phase rows as G1. Not changed (outside garrison scope; 6721 and 6755 also have a few rows with a real mask).

## 5. Compile

Two incremental MSBuild RelWithDebInfo builds of `worldserver`: **EXIT=0**, no warnings on the changed lines (`build_worldserver.log`, `build_worldserver_2.log`).

## 6. Tests

| Test | Result |
|---|---|
| Server start on the live DB (after the SQL + first build) | "World initialized in 1 minutes 45 seconds". The two objective errors above are gone; objectives loaded 20344 → 20346; starters +1; phasing definitions 375 → 259; no new error lines (diffed against the previous start log). |
| Server start with the final build | "World initialized in 0 minutes 36 seconds". Quest, objective, condition, phase and script log lines are identical to the previous start; no new errors (`build/bin/RelWithDebInfo/worldserver_console_garrisonfix2.log`). |
| `garrison_flow_sim.py` (core's quest-availability rules + maps + phases; Horde from 33868, Alliance from 34575) | pre-fix values **1/8**, live **8/8**. Both factions go through the real establishment steps and create the garrison through the intended object (Surveyor / Baros), then reach "Bigger is Better". Pre-fix, Horde reached "Bigger is Better" without a garrison through the 34824 hole. |
| `objective_credit_check.py` (credit source per objective type; SmartAI, KillCredit, SpellEffect.dbc, C++, spawns) | 34375 and 33344 now OK; the only remaining "no credit" objectives are the three intentional cases in §4 |
| In-game | not done (no client) — see §7 |

## 7. Needs an in-game test

0. G10: with a level 1 garrison, Gorsol / Timothy Leens no longer show "!" or offer "Things Are Not Goren Our Way"; at level 2 with the mine built they do, and the goren and Stonetooth are inside. The G10 build was re-run after the server was stopped: EXIT=0 (`build_worldserver_3.log`). G11: at garrison level 2, Serr'ah / Lio no longer offer the menagerie quests; at level 3 they do.

1. Horde: use the Master Surveyor while on "Establish Your Garrison" → garrison movie and teleport; the Surveyor does nothing without the quest; the Ford no longer offers creation to a fresh level-90 character.
2. Horde: "Back to Work" requires marking 6 trees (all 20 are now visible).
3. Horde: "Armed and Dangerous" counts 10 armed slaves (spellclick on Frostwolf Slave).
4. Alliance: Lunarfall NPCs (Maraad/Yrel phase 4, Baros phase 8) stay visible after zone changes and relog now that the inert phase rows are gone; Eventide Landing no longer hides them.
5. Alliance: "Building for Professions" offered by Baros in the garrison; the building credit still triggers (`GarrisonAllianceLevel1.cpp`).
6. "Delegating on Draenor" (34692): decide whether to make it a normal quest after checking that finishing a mission credits criteria 36180.

## 8. Re-audit

`reaudit_fix_items.py`: **16/16 PASS** (`reaudit_fix_items_result.txt`).

Nothing is committed.
