# Gorgrond Quests — Audit + Automatic Fix Pass (2026-09-24)

Pipeline: **AUDIT → VERIFY → BACK UP → FIX → COMPILE → TEST → RE-AUDIT**, same method as the
Tanaan pass (`tools/tanaan_audit/fix_2026_09_23/FIX_REPORT.md`) and the garrison pass
(`tools/garrison_audit/fix_2026_09_24/FIX_REPORT.md`).

## 1. Scope

Every quest of Gorgrond (zone 6721) in the live DB plus the quests linked to them (367 quests,
`gorgrond_quest_ids.txt`): the Horde and Alliance zone storylines, the outpost choice, the tunnel
quests, the Proof of Strength / Trophy quests, bonus objectives, and the hidden tracking quests.
Level-100 garrison content and other zones are out of scope.

## 2. Sources

| Short name | Source |
|---|---|
| LIVE | `draenorcore_world` @127.0.0.1:3307 — what the server loads (read with SELECT; changed only through the SQL files below) |
| MCP | wow-knowledge MCP / LegionCore 2020 dump (`LegionCore_world_2020_04_25.sql`) |
| uwow, world | two further reference world DBs on the same MySQL server (Legion-era) |
| DBC/DB2 | `build/bin/RelWithDebInfo/data/dbc/` — SpellEffect, Spell, Vehicle, Item-sparse, SpellMisc, SpellDuration (the files the server loads) |
| SRC | `game/Handlers/MiscHandler.cpp`, `QuestHandler.cpp`, `Spells/SpellEffects.cpp`, `Entities/GameObject/GameObject.cpp`, `Entities/Unit/Unit.cpp`, `AI/SmartScripts/*`, `Maps/PhaseMgr.cpp`, `scripts/Draenor/gorgrond.cpp`, `Garrison/GarrisonQuest.cpp` |

A single-reference difference was never enough to change data. Every change below is backed by
two references (uwow + world, or uwow + MCP dump), or by the server's own source code.

## 3. Backups and rollback

- `00_git_state.txt`: branch `master` @ `462f837` plus the uncommitted working tree (includes the
  Tanaan and garrison passes). `src_backup/working_tree_uncommitted_before_fix.patch`.
- `src_backup/*.before_fix`: `MiscHandler.cpp` and `gorgrond.cpp` (both identical to HEAD, since
  they had no local changes), `sha1_before_fix.txt`. `gorgrond.cpp.before_sparring_arena` is the
  state before GR9 (after GR3b).
- `db_backup/*.sql`: every touched row as `REPLACE INTO` (the 7 creature spawns, 5 creature
  templates, 4 GO templates, 77 phase_definitions + 204 phase conditions of 6721, quest enders,
  gossip menu 100005, the Drafting Table spellclick, the Command Board starters, Birchus's
  template, and `sparring_*.sql` for GR9). The empty `smart_scripts.sql` / `waypoints.sql` / `smart_scripts_82302.sql` document
  that the tunnel vehicles and Birchus had no rows at all.
- Rollback: run the `_rollback.sql` files in reverse order (`2026_09_24_15` … `_07`), restore
  `src_backup/*.before_fix`, rebuild.

## 4. Findings and what was done

| ID | Finding | Evidence | Action | File |
|---|---|---|---|---|
| **GR1** | Six quest-giver spawns had a spawn `npcflag` without the quest-giver bit, which overrides the template (`ObjectMgr::ChooseCreatureFlags`): Thaelin Darkanvil 75136 ×3 and 81588, Marrow 82732 (all 128 = vendor only) and Limbflayer 76688 (1 = gossip only). Their quests could not be taken or turned in. The reachability check lists 25 quests unblocked by this alone, among them Lost Mole Machines, Deeproot, The Razorbloom, Trophy Hunter of Gorgrond and all 11 Proof of Strength turn-ins. Thaelin is also the giver of 35063 (GR4). | uwow: every spawn of these entries has 0 (inherit); the templates already contain the vendor/repair/gossip bits | spawn npcflag set to 0 | `2026_09_24_07` |
| **GR2** | Glirin 85130, the only ender of Chapter I–III and Growing Wood (35650/35651/35652/35654), had no spawn, so the four quests could not be turned in. | uwow spawn 343607 (only one in any reference); starters 82569/82575 are spawned | spawn ported (guid 610112861, phase 1, npcflag inherited) | `2026_09_24_08` |
| **GR3** | "Xuk It!" (35041, Horde) and "What's Under There?" (36209, Alliance): the three "see where the tunnel leads" objectives had no credit source. The Goren Tunnel goobers summon the "Tunneling" vehicles 81493/81607/81608 (164250/164359/164360, SummonProperties 488), but the templates had VehicleId 0 and no AI, so `EffectSummonType` returned at `!IsVehicle()`. (The pre-fix checker's "OK" for 81646 was a false match on an unrelated Firelands constant.) | uwow and the MCP dump agree: VehicleId 3666/3876/3875 (present in Vehicle.dbc), SmartAI, 19 waypoints, kill credit to the rider at the end of the path | templates, SmartAI and waypoints ported (the reference "pers vis" action 207 does not exist in this core and was left out) | `2026_09_24_09` |
| **GR3b** | Tunnel 1 would still fail after the data port: 164250 has no effect on the caster, so `GameObject::CastSpell` casts it through a world trigger that lives about 100 ms and becomes the vehicle's owner; the vehicle is unsummoned with it (`Unit::RemoveAllControlled`). Tunnels 2 and 3 are cast by the player (effect 1 targets the caster). | SRC + SpellEffect.dbc | new `go_gorgrond_goren_tunnel` (GO 231880): the player casts the goober spell | `gorgrond.cpp`, `2026_09_24_09` |
| **GR4** | Alliance "We Need An Outpost" (35063) could not be completed. The Drafting Table NPC 81119 (spellclick) and the custom GO 400004 both cast 163731 = choice 55; `Player::SendPlayerChoice` only has data for 56/57, logs "unimplemented choiceId" and shows nothing. | SRC + SpellEffect.dbc (163731 → choice 55) | same solution as the Horde counterpart 35151 (`2026_09_11_03`): the Drafting Table gets gossip menu 100005 and the MiscHandler branch accepts entry 81119 → quest 35063, credit 81119, same outpost spells 164050 / 164012. No new menu ID or choice response ID was invented. | `2026_09_24_10`, `MiscHandler.cpp` |
| **GR5** | 74 of the 77 Gorgrond phase_definitions rows are inert (phasemask, phaseId and terrainswapmap all 0). They came from `2026_09_17_17`, which dropped uwow's phaseId. When active they reset the player's phase mask, wiping the bits `playerScript_Garrison_Portals_Phases` sets for the Ogre Waygates (0x80000000 / 0x40000000). | LIVE + uwow (74 rows use phaseId) + `PhaseMgr.cpp`; same fix as Tanaan (`2026_09_20_00`) and the garrison zones (`2026_09_24_00`) | inert rows deleted; the 3 real rows (36, 37, 57) and all conditions kept | `2026_09_24_11` |
| **GR6** | Two quest enders listed by both references are missing: 82476 Khaano for "A Grim Harvest" (35647; he also starts it) and 85431 Altauur for "Reclaiming Property" (36441). The quests were already completable through the other copy of each NPC. | uwow + world; both NPCs spawned in live | enders added | `2026_09_24_12` |
| **GR7** | Horde "The Secrets of Gorgrond" (35557) could not be obtained. `2026_09_13_76` imported the quest row and said its three Command Boards would offer it, but never added the `gameobject_queststarter` rows. | uwow + MCP dump: starters 232416 / 233291 / 237022 (spawned on 1152/1153/1330); the Alliance twin 35556 works through its Bulletin Boards | starters added | `2026_09_24_13` |
| **GR8** | "Laying Dionor to Rest" (33706 Horde / 36443 Alliance) could be accepted but never completed. Its only objective, "Ritual completed" (credit 82384, quest text "Watch Birchus's ritual."), has no source in live, uwow, world, the MCP dump, spell data or scripts. Birchus (82302, giver and turn-in) had no AI in any of them. | objective + quest text; the ritual line already exists as creature_text 82302 group 3 "Rest Dionor, I am sorry it took so long..." (live and uwow); 50 existing ACCEPTED_QUEST → kill-credit SmartAI rows as precedent; `QuestHandler.cpp` calls `AI()->sQuestAccept` | Birchus gets SmartAI: on accepting either quest he says line 3 and gives credit 82384. No reference scripts this ritual, so this is an implementation from the quest text, using existing IDs only. | `2026_09_24_14` |
| **GR9** | The Sparring Arena outpost never worked. Its ability Champion's Honor (164012) and the ten champion summon spells point at C++ scripts (`spell_outpost_champions_honor`, `..._summon`, `npc_outpost_champions_honor_helper`) that came with the imported DB but never existed in this source. "Beatface vs. Boulder" (33662 / 36438) had no giver in live and no way to give credit 82368. The Odd Boulders (Arena Treasures) could not be opened. | Spell.dbc chains: 164012 "Summons an Arena Champion…", ten summon spells (SummonProperties 3528 ally guardian) whose effect 1 holds the champion's enhancement (164017 Beatface's Bloodthirst, 164117 Warmouth's Way, …); Large Boulder 232258 (13 yd from the quest POI) → 169222 → 165805 Summon Beatface 82296; Odd Boulder lock 2285 = 172364, spell 172380 → 172365 Summon Beatface 86303; "Boulder Breaking Anim" 170151 / 172371; uwow + world + MCP dump for the givers 85432 / 85089; uwow for Beatface's line | Implemented the five scripts, with no new IDs. Champion's Honor summons a random champion (which one is not in any source); the champion keeps its own SmartAI abilities, follows you and fights your targets; when it leaves after 60 s you get its enhancement (the kill-count scaling is not in any source and is not implemented). The boulders call Beatface only for the right players: quest in progress for the Large Boulder, Champion's Honor known for the Odd Boulders. Beatface walks to the boulder, plays the break animation, the boulder is hidden for 2 min, and the quest boulder gives credit 82368. 36438 is offered by Altauur 85432 to players who know Champion's Honor. | `gorgrond.cpp`, `2026_09_24_15` |

### Checked and left unchanged

- **35050 Rescue Rangari**: the objectives are type 3 in live and type 0 in the references, but the
  live scripts credit `QUEST_OBJECTIVE_TYPE_NPC_INTERACT` (3). They are consistent, so they were not changed.
- **36564 Bonus Objective: Tangleheart**: live uses Pollen Pod 232491 and the references use 235903. The spawned
  pod is 232491 (24 spawns) and `go_gorgrond_pollen_pod` credits `go->GetEntry()`, so it is consistent.
- **35406 Super Seeds**: live has a local prev/next chain (35402 → 35406 → 35430) that the references
  lack. It is a deliberate chain and was not changed.
- **36368 Lost Lumberjack**: Alliance-only on purpose (`2026_09_13_74`).
- **36563 Bonus Objective: Mistcreep Mire, Hydra Egg 85786 ×25**: the pre-fix checker reported no credit
  source, but that was a false alarm. The eggs are real targets: faction 7, no NON_ATTACKABLE /
  IMMUNE_TO_PC / NOT_SELECTABLE flag, 47 spawns in phase 1. Killing them gives the credit through the
  normal kill path. The checker skipped every creature of type 10 ("not specified"); it now counts
  type 10 when the creature can be attacked.
- **Extra enders/starters in live** (e.g. both Riplash trainer entries, 80922 on 35834): these are additions and harmless.
- **Outpost tracking quests** (Lumber Mill / Sparring Arena 34992/35049/35064/35149, Active Choice
  36249–36252): the building spells complete them in retail. The gossip path (Horde since `2026_09_11_03`, now also
  Alliance) does not. Nothing in the DB depends on them (no PrevQuestId or condition uses them).
- **Tunnel vehicles after the ride**: 81493/81608 have no despawn row in the references (only 81607 does) and an
  infinite summon duration (SpellDuration 21). This does not leave vehicles behind: `Unit::_ExitVehicle`
  dismisses a minion vehicle owned by the rider, and the ride aura removal ejects the rider.
- **SmartAI errors for "Dragonmaw Transporter" 2318800–2318803** in the start log: these are an unrelated creature;
  their path IDs only happen to share numbers with the tunnel GOs. They are pre-existing and not touched.

## 5. Compile

Incremental MSBuild RelWithDebInfo build of `worldserver` (VS 2022, v143): **EXIT=0**. The build produced no
warnings on the changed lines. The warnings in the log are pre-existing ones in `Guild.h` and older
`gorgrond.cpp` code (`build_worldserver.log`).

## 6. Tests

| Test | Result |
|---|---|
| Server start after SQL `_07`–`_12` + build (`build/bin/RelWithDebInfo/worldserver_console_gorgrondfix.log`) | "World initialized in 1 minutes 17 seconds". Versus the previous start: creature_questender +2, phasing definitions 259 → 185, SmartAI scripts +6 entries, SmartAI waypoint paths 428 → 431 (+19 points), C++ scripts and script names +1 (`go_gorgrond_goren_tunnel`, no unassigned-script warning). Error-type lines: 80 572 before and after, with the same messages. |
| Server start after `_13` (`worldserver_console_gorgrondfix2.log`) | "World initialized in 0 minutes 48 seconds"; gameobject_queststarter 951 → 954; same 80 572 error-type lines. |
| Server start after `_14` (`worldserver_console_gorgrondfix3.log`) | "World initialized in 0 minutes 34 seconds"; SmartAI scripts 20784 → 20785 (Birchus); no error mentions 82302/82384 (the only hit is an unrelated, pre-existing Modelid3 warning); same 80 572 error-type lines. |
| Build with the GR9 scripts (`build_worldserver_2.log`) | **EXIT=0**; no warning in the new code (lines 1252–1600 of `gorgrond.cpp`) |
| Server start after `_15` (`worldserver_console_gorgrondfix4.log`) | "World initialized in 1 minutes 26 seconds"; C++ scripts 6167 → 6172, script names 7101 → 7103, creature_queststarter +2, conditions 9121 → 9123; no error mentions any GR9 ID; same 80 572 error-type lines. |
| `reaudit_fix_items.py` | **29/29 PASS** (`reaudit_fix_items_result.txt`) |
| `objective_credit_check.py` (credit source per objective type) on all 367 quests | objectives without a credit source **19 → 11**: 81647/81648 (both tunnel quests), 81119 (outpost) and 82384 ×2 (Laying Dionor to Rest) fixed, 81646 now has a real source, and 85786 (Hydra Egg) was a false alarm. The checker now also scans `game/Handlers`, where the gossip/choice credits live, and counts attackable type-10 creatures (`objective_credit_before.txt` / `_after.txt`). All 11 remaining objectives belong to quests no player can obtain (§8). |
| `gorgrond_reachability.py` (starter/ender spawned, visible to the base phase, quest-giver flag; pre-fix replayed from the backups) | quests with a visible starter **and** ender: **125 → 145**, offerable 139 → 150, turn-in possible 176 → 201. 31 quests changed, listed in `gorgrond_reachability_result.txt`. |
| In-game | not done (no client), see §7 |

## 7. Needs an in-game test

1. Goren Tunnels, on 35041 (Horde) or 36209 (Alliance): each tunnel gives a ride, credit at the end, then ejects you. Test tunnel 1 (231880, the new script) first.
2. Alliance Drafting Table (6303, 696): the gossip shows the two outpost options, and choosing one completes 35063 and teaches the ability. Also check that Durotan still works for Horde 35151.
3. Glirin (6059, 102) accepts Chapter I–III and Growing Wood. Birchus (7000, 955): accepting "Laying Dionor to Rest" makes him say his line and completes the objective; he then accepts the turn-in.
4. Thaelin Darkanvil, Marrow and Limbflayer show quest markers and still sell/repair.
5. The Gorgrond Ogre Waygates stay visible after a quest update or a relog. The phase 2/4 content of 35235 / 35510 / 35136 is unchanged.
6. Horde Command Board offers "The Secrets of Gorgrond" at level 92+, and Durotan accepts it.
7. Sparring Arena (choose "Savage Fight Club" at the Drafting Table / Durotan): Champion's Honor summons a champion that follows you, uses its abilities, fights your targets and leaves after 60 s, giving its enhancement buff.
8. Alliance with Champion's Honor: Altauur 85432 (6975, 870) offers "Beatface vs. Boulder". Clicking the Large Boulder (6786, 923) calls Beatface, who says his line, walks to it and breaks it; the objective completes and Altauur (6789, 906) takes the turn-in. Without the quest the boulder does nothing.
9. Odd Boulders (25 in Gorgrond): with Champion's Honor, clicking one calls Beatface, who breaks it (the chest under some of them has no loot in any source). Without the ability nothing happens. If the client does not cast the lock spell 172364 by itself, the boulder cannot be clicked at all; check this first.

## 8. Not fixable without inventing data (report only)

### The 11 objectives still without a credit source

None of them can block a player: every one belongs to a quest that nothing in live, uwow, world or
the MCP dump lets a player obtain.

| Quest | Objectives | Why it cannot be fixed, and why nobody can get the quest |
|---|---|---|
| 33516 Un-Safety First | 4 × GO 225671–225674 | The objects exist nowhere: no gameobject_template in any DB and no entry in the client's GameObjects.db2. The quest is started by item 107269, which drops or is sold nowhere (no loot, vendor or item-loot row in any DB). |
| 33592 Beastly Beastmaster | NPC 75297 | Iron Beastmaster has no spawn and no credit source anywhere. The quest has no giver in any reference. |
| 33705 Sacking the Saberon Stronghold | NPC 82368 | No credit source anywhere. The quest has no giver and no turn-in in any reference. |
| 34413 Lumberstruck | NPC 78490 ×100 | No credit source anywhere. The quest has no giver and no turn-in in any reference. |
| 37945 / 37996 The Silent Skull: Taking from the Taker | talk to Gu'rakh 90285; GO 239964 | Gu'rakh has no spawn anywhere. The MCP dump has the 239964 "Cauldron" template but no spawn of it. The quests are started only by spell 180201 (QUEST_START), which nothing casts in any source. Their chain (37941–37944) has no giver either. |

### Coverage check: quests filed under Gorgrond subzones

The 367-quest scope was built from ZoneOrSort 6721. AreaTable.dbc lists 94 subzones of 6721; only 6
quests use one of them and were outside the scope: 35151 (handled, GR4), 34724 / 35881 (bonus
objectives, all credits OK), 36520, 33662 and 36438 (below).

### 36520 "Bonus Objective: Tailthrasher Basin" — cannot be switched on by data

Live has Method 2 + AUTOCOMPLETE; uwow and world both have QuestType 3 like the other bonus objectives.
No quest giver exists in any source, so in live it is never offered. Setting Method 3 would not help:
`ObjectMgr::LoadBonusQuests` registers only quests that have a COMPLETE_QUEST criteria in the client's
Criteria.db2. 36564 has one (criteria 26403), 36520 has none. It is left unchanged.

### Sparring Arena: what GR9 could not cover

- **Horde "Beatface vs. Boulder" (33662)**: its giver Rakthoth 85089 and turn-in Rakthoth 82222 have no spawn in any
  source, so it stays unobtainable (the giver row and the condition are in place for when Rakthoth is added).
- **Arena Treasure loot**: the chests under the Odd Boulders (Ancient Titan Chest, Aged Stone Container, …) have loot ID 0
  in live and uwow and no loot rows anywhere; uwow has 23 of them, live 10. The 25 "Tracking: Arena Treasure" quests have
  no rewards in any source. Breaking a boulder therefore gives nothing, and the missing 13 chests were not ported.
- **Champion's Honor details**: which champion is summoned and how the enhancement scales with kills are not in any
  source. It picks a random champion and grants the enhancement named in the spell data.
- **Outpost tracker quests** (34992/35049/35064/35149, 36249–36252) are still not completed by the gossip outpost choice.
  GR9 uses "knows Champion's Honor" as the Sparring Arena check instead, so nothing depends on them.
- **"Shredder vs. Saberon" (36439)**, the Lumber Mill counterpart from the same giver, is not gated by outpost and was not changed.
- **Credit checker**: `objective_credit_check.py` now lists 33705 "Sacking the Saberon Stronghold" as OK because it
  shares credit 82368. The script only gives it for 33662 / 36438, and 33705 still has no giver anywhere.

### Other gaps (unchanged)

| Quest(s) | Why |
|---|---|
| 33660, 33661, 33663, 33685, 33689, 33695 | Rakthoth 82222 / 82225 / 85089 has no spawn in any source |
| 35036, 36508 Is This One of Yours?; 35487 We Burn the Dead; 36482 A Green Ogron? | Rexxar 83569 and Cutter 82274 have no spawn in any source |
| 33557 Muddy Waters; 34004 Hansel, Report; 34006 Build Us A Backdoor; 35247 / 36832 (Bony Xuk 85980); 36833 (85278) | Jagahari 75217/75291, Hansel 75143, Durotan 77017 (summoned by 78272's SmartAI), Spirit of Bony Xuk and Rangari 85278 have no spawn in any source |
| 33534, 33709, 33766, 33767, 34008, 35431, 36497, 36572, 33693, 33713, 33753, 33844 | no starter in any reference (granted by scripts or areas in retail) |
| 36344 Feeding An Army (Horde), 36913 / 36944 / 36973 / 36985 / 36995 / 37032 / 37050 / 37095 (Riplash training) | garrison building NPCs with no spawn in any source |
| GO 400004 (custom Alliance Drafting Table) | still casts choice 55 and does nothing; the Drafting Table NPC next to it now works. Owner decision: remove it or re-point it. |
| Outpost buildings | the building GOs are never shown (no phase grant); cosmetic |
| Command Boards 232416 / 233291 / 237022 | uwow also lists 33918, 36952, 36953 on them; these are garrison quests outside the Gorgrond scope and were not changed |
| Birchus creature_text group 0 | a garbled French line stored in the English `text` column; unused by the new script, not changed |

## 9. Re-audit

`reaudit_fix_items.py`: **29/29 PASS**. Re-run with
`python tools/gorgrond_audit/fix_2026_09_24/reaudit_fix_items.py <mysql cnf>`.

Nothing is committed.
