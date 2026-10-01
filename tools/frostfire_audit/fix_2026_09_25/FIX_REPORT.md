# Frostfire Ridge Quests — Audit + Fix Pass (2026-09-25)

Pipeline: **AUDIT → VERIFY → BACK UP → FIX → TEST → RE-AUDIT**, same method as the Tanaan, garrison and Gorgrond passes.
Trigger: "Eatercology: the mobs don't drop the quest item" (after the Farseer's Rock fix, garrison pass G21), then "check and fix all of Frostfire".

## 1. Scope

Every quest whose ZoneOrSort is Frostfire Ridge (6720) or one of its subzones (AreaTable parent chain, `frostfire_areas.txt`;
garrison areas 7004/7096/7103/7104/7210 left to the garrison pass), plus quests with ZoneOrSort ≤ 0 whose starter or ender is
spawned in those areas: **415 quests** (`frostfire_quest_ids.txt`) — 369 zone quests, 16 garrison campaign (-401), 21 follower /
garrison support (-403), others. 158 are hidden tracking quests (flag 0x400), ~70 are unused/test/garrison-summoned content
(`REUSE`, `<UNUSED>`, `TEST`, Nemesis, Lumber Mill, Trading Post, Menagerie …).

## 2. Sources

| Short name | Source |
|---|---|
| LIVE | `draenorcore_world` @127.0.0.1:3307 (read with SELECT; changed only through the SQL files below) |
| MCP / dump | wow-knowledge MCP = `LegionCore_world_2020_04_25.sql` (parsed directly: loot, spawns, quest relations, SmartAI) |
| uwow, world | reference world DBs on the same MySQL server |
| Map data | `build/bin/RelWithDebInfo/data/maps/*.map` (terrain, GridMap math) and `mmaps/*.mmtile` (navmesh incl. WMO/M2) |
| DBC/DB2 | AreaTable, SpellEffect, Spell, Item-sparse (StartQuest) |
| SRC | `GameObject.h` (`GetLootId`: only chests / fishing holes loot), `QuestDef.h` flags, loot rules |

Every change is backed by uwow **and** the dump (identical values), plus world where it has the data, or by the server's own map data.

## 3. Tools (all read-only)

| File | What |
|---|---|
| `frostfire_audit.py` → `frostfire_audit_result.txt` (`_before.txt`) | S/E starters & enders spawned; I item objectives: every loot source (via `lootid`, chest loot id, spell CREATE_ITEM + caster, SmartAI add-item, containers), source spawned, live chance vs uwow vs dump, reference-only sources; Z quest-related spawns under the ground |
| `frostfire_reachability.py` → `reachability_before/after.txt` | Gorgrond tool without its PRE-FIX replay: offerable / turn-in-able by a visible NPC/GO, others classified |
| `relations_vs_refs.py` → `relations_vs_refs.txt` | starters/enders of the unreachable quests in live / uwow / world with spawn counts |
| `tools/garrison_audit/objective_credit_check.py` → `objective_credit_before/after.txt` | credit source per NPC / GO / talk objective |
| `terrain_height.py`, `navmesh_height.py`, `nearest.py`, `scan.py` | ground height from the server's map data (validated against saved character positions) |
| `reaudit_fix_items.py` → `reaudit_fix_items_result.txt` | re-audit of every fix below |

## 4. Findings and what was done

| ID | Finding | Evidence | Action | File |
|---|---|---|---|---|
| **FF1** | **Eatercology** (33444, 10× Mote of Frostfire 102091): Burning Slagmaw (72348, 24 spawns in the quest area) dropped it at **-0.22 %** | uwow and dump -7.4891 (Icejaw Rockbiter -100 / Vicious Acidmaw -10 already at or above the references) | chance -7.4891 | `2026_09_25_05` |
| **FF2** | **Tar Get of Opportunity** (34072, 5× Glob of Sticky Tar 109080): Black Tar (77103, 16 spawns) had `lootid` 0 and no loot → the item could not drop | uwow + dump: lootid 77103, 2 rows | lootid + the 2 rows | `2026_09_25_05` |
| **FF3** | **Lurkers** (34344): Engorged Ice Lurker (80030) had `lootid` 0 and no loot | uwow + dump: lootid 80030, 4 rows | lootid + the 4 rows | `2026_09_25_05` |
| **FF4** | **The Fractured Hammer** (36205) / **Trega's Tailoring Kit** (36301) start from their item (Item-sparse StartQuest 114965 / 114973). Dorogg the Ruthless (74254) dropped them only to players who already have the quest (negative chance) — impossible | uwow + dump: +15.7895 / +18.1959 | positive chances | `2026_09_25_05` |
| **FF5** | From Their Cold Dead Hands (36417): Grimfrost Wolfslayer row had chance **0** (never drops) | uwow + dump -0.7153 | -0.7153 | `2026_09_25_05` |
| **FF6** | Follow-up screenshot: **Smeltcraft** (33838) 0/20 Fomic Ore, Na'Shra's Mining Pick equipped, deposit cannot be used. Fomic Ore Deposit 226872 is a chest with GO flag 0x4 (usable only when the server activates it). `LoadGameObjectForQuests` only adds a chest whose loot has a quest drop (negative chance); live pointed it at loot 226872 (Fomic Ore +100), so it was never activated. The only such chest on Draenor maps (scan of every flag-4 chest with quest-objective loot). | uwow + dump: data1 = 51463, data3 (consumable) = 1; live already has loot 51463 = Fomic Ore -100 | data1 51463, data3 1. Lock kept at 43 (kneeling open, 988 live GOs): the references' lock 2175 has only spell keys (155079 Mine Node / 153274), which `Spell::CanOpenLock` ignores and nothing grants | `2026_09_25_08` |
| **K1** | Follow-up ("Fury of Frostfire: no Kron slain?"). Kron 72631 had no spawn / summon / script in any source; the user added him and a second Draka (Eatercology turn-in spot) in game with `.npc add` (guids 610113002 / 610113001). 32985 stayed 0/1: `Die.Command.Mode = 1` makes `.die` kill without player damage, so `IsDamageEnoughForLootingAndReward` is false and no credit is given. | uwow's sniffed quest_poi_points: 32985 blob 1 (objective 0, single point) = (6641, 3238); 33444 blob 0 = (7065, 2980), 2.5 yd from the user's Draka. Terrain 261.88 / 179.10. | Both rows recorded in a migration (user agreed); Kron moved to the objective POI point, facing Drek'Thar; Draka kept as placed. Kill Kron normally (or `.damage`) for the credit. | `2026_09_25_09` |
| **GZ1** | Follow-up screenshot: **Grinding Gears** (34034) — "deliver the payment to Gazlowe near Thunder Pass", Gazlowe is not there. Gazlowe 77928's only spawn (610111976, migration 2026_09_09_14) stood in the Frostwall garrison area of map 1116: that migration took uwow's POI blob 0 for Rokhan's position (Rokhan has no spawn there), and a garrison owner is on the garrison map inside Frostwall. No spawn of 77928 in any reference. | uwow sniffed POIs: 34034 turn-in (-1) and 34035 giver (32) = (6027, 2725); 34035 turn-in and 34040 / 34041 giver = (5984, 2613), 20 yd S of the Iron Stonegrinder 228034. Both area 7014 Thunder Pass, flat ground. | 610111976 moved to (6027, 2725, 209.59); new 610113003 at (5984, 2613, 222.83); npcflag 3 / phaseMask 65535 as before. | `2026_09_25_10` |
| **GE1** | Follow-up (`.gps` at 6225.8, 2235.4 in the Siegeworks): **Wanted: Overlord Blackhammer** (34039) complete, no NPC to turn it in. Goblin Engineer 78323 (ender of 34039-34042) was placed by choice at (6032, 2440) in 2026_09_09_15; the map's "?" is the 12-point turn-in polygon, so it pointed to the Siegeworks' middle. 34078 Payment Due (next in the chain) had no starter. | uwow sniffed POIs: giver (32) of 34039 = (6033, 2219), of 34042 = (6041, 2219). uwow, world and dump: 78323 starts 34078. | Moved to (6033, 2219, 153.26). Second spawn 610113004 at 34078's giver point (6393, 2251) inside Blackhammer's fortress (WMO floor, navmesh 186.36), where 34039 ends and 34078 is handed out. Starter row (78323, 34078). Third spawn 610113005 at the user's .gps spot (the "?" centre), added by the user with `.npc add` and recorded as-is. | `2026_09_25_11`, `_13` |
| **PD1** | 34078 **Payment Due for Services Rendered** (next after 34039): objective "Gazlowe brought to roof" (credit 77928) is an escort scene with no script / credit in any source | live, uwow, world, dump | QUEST_FLAGS_AUTOCOMPLETE at the user's request, like the rest of the chain (2026_09_09_15). Ender Gazlowe 78466 already spawned on the three garrison maps at the sniffed turn-in points. | `2026_09_25_12` |
| **POI1** | User request after checking in game that the Goblin Engineer at (6033, 2219) works: the 34039 turn-in "?" should point there. Its turn-in blob (0, objective -1) was the 12-point polygon around the whole Siegeworks, so the "?" sat in its middle (6225, 2235). The Engineer the user added there with `.npc add` (610113005) was not visible in game - cause not found (`.npc near` reads the DB, not the world); left in place. | uwow: 34039 giver blob (32) = (6033, 2219) | Blob 0 = one point (6033, 2219). | `2026_09_25_14` |
| **AW1** | User request: fix 36136 **Garrison Campaign: Awakening** (Gorgrond). Duurg 84153 (kill objective) is spawned as in uwow / dump. Choluna 88530 had no spawn anywhere, no ender existed for 36136 nor a starter for its chain quest 36342, and nothing gave the "Speak to Choluna" credit 84185. | uwow sniffed POI: turn-in (7245, 1719), objective 84185 (7243, 1718); uwow + world: 88530 ends 36136, starts 36342. Terrain 98.10. | Spawn 610113006 at (7245, 1719, 98.1), npcflag 3; ender / starter rows; AIName SmartAI + gossip hello -> KILLEDMONSTER 84185 -> invoker (the live pattern of 17116 / 17440 / 17885). | `2026_09_25_15` |
| **PF1** | User request: fix 36342 **Primal Fury** (next after Awakening, Talador). Its five "meet" objectives (Rokhan 85054, Gorgorek 85042, Azuka Bladefury 85046, Choluna 85334, Witness bunny 85238) had no spawn and no credit in any source; in retail a scene gave them (spells 170413 Summon Choluna / 170316 Saw Grommash, cast by nothing in any source). | uwow sniffed POI: one point per objective (WorldMapArea 946). Grom'kar factions 7 / 2719 are not hostile to 35. | Spawns 610113007-011 at the POI points (Rokhan 6.7 yd off the sloped bank), gossip hello -> own kill credit for the four NPCs, OOC-LOS 20 yd bunny (invisible Generic Bunny display, not selectable) -> 85238 only while 36342 is in the log. | `2026_09_25_16` |
| **AW2** | Follow-up screenshot at Duurg: the minimap does not show his objective. Duurg's blob (36136 BlobIndex 2, his spawn point) had ObjectiveIndex 0; QueryHandler sends the objective of that index, so it went out as "Speak to Choluna". 36342's five objective blobs (6-10) have the same fault (all ObjectiveIndex 0) - not changed, user asked for this one only. | uwow: blob 2 QuestObjectID 84153 (Duurg, live objective Index 1) | ObjectiveIndex 1. | `2026_09_25_17` |
| **Z1** | Farseer Drek'Thar 74330 (giver/ender of **Fury of Frostfire** 32985, migration 2026_09_09_03) 3.2 yd inside the slope: Z copied from an object 14 yd away | terrain 263.42 at (6741, 3244); slope 1.4 yd/yd | nearest gentle walkable spot (6740.5, 3242.0, 261.63), 2.1 yd | `2026_09_25_06` |
| **Z2** | Frostwolf Champion 73097 (giver of Where's My Wolf?! 33826, migration 2026_09_12_14) 4.6 yd under the ground: Z copied from a spawn 40 yd away | terrain 125.74 | Z = 125.74 | `2026_09_25_06` |
| **R1** | Wanted: Overlord Blackhammer (34039) / A Fellow Gearhead (34042) had no starter, so the Iron Siegeworks chain 34040 → 34042 → 34039 stopped | uwow, world **and** dump: starter Goblin Engineer 78323 (already the ender) | 2 starter rows | `2026_09_25_07` |
| **R2** | Kal'gor the Honorable 74223 — only giver/ender of Articles of the Fallen (32804) and ender of **They Rely on Numbers** (32929) — had no spawn: both could be taken but never turned in | uwow + dump: same spawn (6968.48, 4669.31, 186.859); terrain 186.78 | spawn guid 610113000, phaseMask 65535 like Ligra 74222 beside it (2026_09_09_21) | `2026_09_25_07` |

Effect (`reachability_before/after.txt`): offerable 132 → 135, turn-in possible 162 → 163, **both 131 → 134**.

## 5. Not changed — needs a decision or has no data

| ID | Quest | Why |
|---|---|---|
| ~~U1~~ | 32985 Fury of Frostfire | Resolved by K1 (Kron spawned at the sniffed objective POI point). |
| U2 | 34035 I Know The Drill!, 34040 Maker's Mark, 34041 Four Finger Discount, 34042 A Fellow Gearhead (Iron Siegeworks) | Auto-complete since 2026_09_09_15 / earlier (user request), so their objectives do not block; only the NPCs to talk to matter (GZ1). For the record: the objectives have no spawn in any reference, but uwow's sniffed POIs give single points for most of them (Drill Clutch 228511 / 228562 (5979, 2617), Kruk Ironjaw 78040 (5939, 2559), Nakeeta Coldtalon 78041 (5985, 2566), Blackrock Cog (6003, 2158), Condensed Geyser Gas (6113, 2167), Carbonfrost Flamecore (5897, 2303), Thaelin Darkanvil 77161 (6258, 2101)). The 8 Siege Parts GOs (228859-228862) are spawned as in uwow, but their spell 157948 is not in this client's Spell.dbc, so they give no credit (78126); Thaelin's type-0 objective has no credit source. Not built. |
| U3 | 33527 Last Steps | uwow + dump only have the Chain Scene Vehicle (75104) kill-credit script; nothing summons the vehicle and Gorr'thog Kill Credit 75757 has no source. |
| U4 | 34069 / 34093 Getting the Points | Item 109056 only from GO 230858 "Toothed spear of the Thunderclan": no template in live, no spawn anywhere. |
| U5 | 36457 Bypassing Security | credit 85486: no source anywhere. |
| U6 | 15 quests without any starter (e.g. 33921 Stolen Axes, 33924 Saberon Matriarch, 33952 The Hunting Party, 34063 Enemies Above, 34376 Ore Not to Be, 34377 The Portal Home, 34588 / 35251 The Bounty of Bladespire, 35341, 35883, 36953) | Most carry flag 0x4000 (not generally available); the references have no starter either. |
| U7 | Eatercology GO "Pillaged Caravan Goods" 237298 | Its loot row (25 %) is dead: type 10 goober, which never loots (`GetLootId`), it casts 177658 "Magnarok Kill Credit". Same in every reference. The mobs (FF1) are the source. |
| — | Z check, 5 GO spawns (Fomic Ore Deposit ×4, Frostwolf Traveler's Pack) far under the terrain | Positions identical to uwow's sniffed rows (caves the navmesh does not cover) — correct, unchanged. |

Eatercology itself is auto-complete since 2026_09_09_02 (user request), which is why Fjks already has it complete.

## 6. Backups and rollback

`00_git_state.txt`, `src_backup/working_tree_uncommitted_before_fix.patch` (no source file changed in this pass).
`db_backup/`: `creature_loot_template.sql` (the 4 changed rows; entries 77103 / 80030 had none), `creature_template_77103_80030.sql`,
`creature_spawns.sql` (610111974, 610112528; no 74223 spawn, no guid 610113000), `creature_queststarter_34039_34042.sql` (empty: no rows before), `gameobject_template_226872.sql`, `gameobject_loot_template_51463_226872.sql` (unchanged, for reference), `creature_gm_spawns_610113001_610113002.sql` (the user's two `.npc add` rows), `creature_gazlowe_77928.sql`, `creature_goblin_engineer_610111977.sql`, `quest_template_34078.sql`, `creature_gm_spawn_610113005.sql`, `quest_poi_34039.sql`, `quest_poi_points_34039.sql`, `creature_template_88530.sql`, `creature_template_primal_fury.sql`, `smart_scripts_primal_fury.sql`, `quest_poi_36136.sql`.
Rollback: `2026_09_25_17/16/15/14/13/12/11/10/09/08/07/06/05_…_rollback.sql` in that order (`_13` is a no-op: the row is the user's own). `_13` was not run: it only restates the row the user's `.npc add` saved (identical values).

## 7. Tests

| Test | Result |
|---|---|
| Migrations applied | every statement hit the expected row count (1 / 2 / 4 rows); `_08` applied with the worldserver stopped |
| `reaudit_fix_items.py` | **19/19 PASS** (`reaudit_fix_items_result.txt`) |
| `frostfire_audit.py` diff | gone: the 2 "under the ground" lines, the 4 flagged loot lines (Slagmaw, Black Tar, Engorged Ice Lurker, Wolfslayer; Dorogg now matches the references), the 5 missing starter / ender lines; no new line |
| `objective_credit_check.py` | unchanged (20 objectives without a source — all in U1–U5 or unused / garrison-summoned quests) |
| Build | not needed (DB only) |
| Server | the user's worldserver (PID 14472) was running while the migrations were applied — the changes take effect after its restart. Not started by this pass; not tested in game. |
