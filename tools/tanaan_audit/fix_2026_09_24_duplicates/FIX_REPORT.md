# Tanaan Jungle Intro — Duplicate NPCs (2026-09-24)

Report: "duplicate NPCs in the Tanaan intro". Same pipeline as the earlier passes: audit → verify →
back up → fix → compile → test → re-audit.

## Causes found (map 1265)

1. **Story-step copies shown together.** Tanaan is phased by `playerScript_enter_tanaan::UpdatePhaseMask`
   (tanaan_jungle.cpp), which sets TanaanPhases bits by quest status. Migrations `2026_09_06_00` … `_07`
   gave 15 NPCs their story-step bits after live testing (Khadgar at each hub, Liadrin, Maladaar, the
   cave-reveal NPCs, the quest-giver Yrel). `2026_09_17_16` then set every map-1265 creature that was
   not 1/65535 to 65535, so each of these is visible next to the copy it replaces. That migration
   worked around NPCs vanishing after relog; the real cause (PhaseMgr resetting the mask to 1) was
   fixed separately by `2026_09_20_00`.
2. **Stacked spawns.** 34 spots where one creature entry is spawned 2–8 times within 1.5 yd, e.g.
   Grommash Hellscream ×3, Moriccalas ×8, Archmage Khadgar 78560 ×3 (610112858–860, in no reference,
   GM-style rows), Nevo, Tormented Soul, Khadgar Shield Targets, Axebeaks, 12 Liberated Karabor Prisoner pairs.
3. **Two Yrels at the start of the "Yrel" escort.** uwow's quest giver (78994, guid 1384289) was kept after
   `2026_09_06_05` moved the quest-giver role to Yrel 79794 four yards away.
4. **The quest-giver Yrel came back after the turn-in.** `UpdatePhaseMask` removed PhaseYrelQuestGiver
   only while the Yrel quest was COMPLETE; once REWARDED, the Kill Your Hundred branch re-added it.

## Fixes

| ID | Change | File |
|---|---|---|
| T1 | The 15 deliberate phase values restored (each only if still 65535) | `2026_09_24_17` |
| T2 | 43 surplus stacked spawns deleted. At each spot the number of copies uwow has is kept (at least one), lowest guids first. Crowds that uwow also stacks with overlapping phases (Blackrock/Iron Grunt groups, arena brawlers) are unchanged. No deleted guid is used by smart_scripts, addons, formations, pools, events, linked respawns or C++. | `2026_09_24_18` |
| T3 | The superseded start Yrel 1384289 deleted; the turn-in Yrel at the destination (1384305) is kept | `2026_09_24_18` |
| T4 | PhaseYrelQuestGiver is also cleared when the Yrel quest is REWARDED | `tanaan_jungle.cpp` |
| T5 | "Kill Your Hundred": Khadgar never went into the arena and the arena stayed empty (reported in game). The quest is taken ~175 yd from Kargath; the arena scene (945) does not move the player, so Kargath's 80 yd searches found nobody (no "[KARGATH DEBUG]" line after the accept in Server.log). Now a player who is still outside is moved onto the arena floor just before the scene starts (Khadgar's timer and on login), and uwow's arena Khadgar (258746) is spawned in PhaseArenaOrcs. | `tanaan_jungle.cpp`, `2026_09_24_20` |
| T6 | "Yrel" could not be turned in (reported in game, "You need to be closer"): the turn-in Yrel, Maladaar and the mounted Liadrin stood within 2 yd of each other at the escort end point, and Liadrin's horse covered Yrel. uwow shows them in different phases (3351 vs 3356). Liadrin and Maladaar moved ~4.5 yd onto two uwow floor spots of the same hub; the turn-in Yrel is now in PhaseYrelQuestTaker, which the escort grants the moment it ends, so only one Yrel is there at a time. | `2026_09_24_21` |
| T7 | Found while checking the rest of the chain: at the Bled Dry hub each Horde quest giver stands exactly on its Alliance twin (Korag/Taag, Ashka/Rephuura; uwow stacks them too, retail shows each faction its own), so a click can pick the other faction's NPC. The four givers now hide from players of the other faction (personal invisibility list, same mechanism as the existing quest-accept hides); GMs see all four. | `tanaan_jungle.cpp` |

Also checked for the rest of the chain (Keli'dan → The Home Stretch): every objective has a credit source and the four item objectives drop in Tanaan; the other quest NPCs that stand close together are normal group stands about 2 yd apart, none of them mounted on top of another.

The base-dump phase values (169–187) were not restored: they overlap bits that every
player has, so they would not hide anything.

## Backups and rollback

`src_backup/tanaan_jungle.cpp.before_kyh` is the state before T5, `….before_faction_givers` before T7; `db_backup/creature_yrel_turnin_hub.sql` holds the three rows before T6.

`00_git_state.txt`, `src_backup/tanaan_jungle.cpp.before_fix`, `db_backup/creature_deleted_duplicates.sql`
(the 44 deleted rows), `db_backup/creature_phase_restore.sql` (the 15 rows before T1). Rollback: run
`2026_09_24_18_…_rollback.sql`, then `2026_09_24_17_…_rollback.sql`, restore the source copy and rebuild.

## Tests

| Test | Result |
|---|---|
| Build (`build_worldserver.log`) | EXIT=0; no warning in the changed lines |
| Server start (`build/bin/RelWithDebInfo/worldserver_console_dupfix.log`) | "World initialized in 1 minutes 34 seconds"; same 80 572 error-type lines as the previous start |
| Stack scan after the fix | only the 10 crowd stacks uwow also has remain |
| `reaudit_fix_items.py` | **6/6 PASS** |
| In game | not done. Check Khadgar at each hub, Grommash, Moriccalas and the two Yrel spots, and that the quest-giver Yrel is gone after "Yrel" is turned in |
