# Tanaan Bulk Audit Report

Generated: 2026-09-23T19:18:43.727087+00:00

Source DB: `127.0.0.1:3307/draenorcore_world` (280 read-only queries issued)

## Summary

- **VERIFIED_DEFECT**: 2
- **LIKELY_DEFECT**: 17
- **UNRESOLVED**: 13
- **NO_ISSUE_FOUND**: 6

## VERIFIED_DEFECT (2)

### [creature_exists] NpcAriokVanguard (entry 785560) has no creature_template row

- Subject: creature `785560` (faction: n/a)
- Evidence: creature_template lookup returned 0 rows for this entry, but it is referenced in tanaan_jungle.h.
- Source refs: tanaan_jungle.h:NpcAriokVanguard=785560, creature_template

### [creature_exists] NpcHaomi (entry 827810) has no creature_template row

- Subject: creature `827810` (faction: n/a)
- Evidence: creature_template lookup returned 0 rows for this entry, but it is referenced in tanaan_jungle.h.
- Source refs: tanaan_jungle.h:NpcHaomi=827810, creature_template

## LIKELY_DEFECT (17)

### [quest_objectives] QuestCostOfWar (quest 34420, 'The Cost of War') has no quest_template_objective rows

- Subject: quest `34420` (faction: both)
- Evidence: A quest with zero objective rows may be intentional (e.g. a pure reward/flag quest granted and immediately turned in by code, as seen for QuestOnslaughtEnd at tanaan_jungle.cpp ~line 1427-1434) - flagged as likely rather than verified since this was not cross-checked per-quest against its grant path.
- Source refs: quest_template_objective

### [quest_objectives] QuestGaNarOfTheFrostwolf (quest 34442, 'Ga'nar of the Frostwolf') has no quest_template_objective rows

- Subject: quest `34442` (faction: both)
- Evidence: A quest with zero objective rows may be intentional (e.g. a pure reward/flag quest granted and immediately turned in by code, as seen for QuestOnslaughtEnd at tanaan_jungle.cpp ~line 1427-1434) - flagged as likely rather than verified since this was not cross-checked per-quest against its grant path.
- Source refs: quest_template_objective

### [creature_spawn] NpcFelguard (entry 42874) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `42874` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [creature_scriptname] NpcThrallTanaanBoats (entry 78553) has ScriptName='npc_thrall_tanaan_boats' with no matching registered script found in tanaan_jungle.cpp

- Subject: creature `78553` (faction: n/a)
- Evidence: Searched tanaan_jungle.cpp for a `class X : public CreatureScript/GameObjectScript { X() : ...Script("name") ... }` registration matching this exact string. Not found there - the script may legitimately live in a different file (this tool only scans tanaan_jungle.cpp, per its Tanaan-specific scope), so this is likely rather than verified.
- Source refs: creature_template.ScriptName (entry=78553)

### [creature_spawn] NpcIronGrunt (entry 78883) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `78883` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [creature_spawn] NpcArchmageKhadgarSum (entry 80244) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `80244` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [creature_spawn] NpcShadowRitualist (entry 81711) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `81711` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [creature_spawn] NpcCannonTurret (entry 86690) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `86690` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [creature_spawn] NpcGunTurret (entry 86691) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `86691` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [creature_spawn] NpcBlackRockTrigger (entry 300005) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp

- Subject: creature `300005` (faction: n/a)
- Evidence: No static spawn found in creature, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: creature, tanaan_jungle.cpp (Summon* scan)

### [gameobject_spawn] GobSouthSpire (entry 236691) has no gameobject rows and is never passed to SummonGameObject() in tanaan_jungle.cpp

- Subject: gameobject `236691` (faction: n/a)
- Evidence: No static spawn found in gameobject, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: gameobject, tanaan_jungle.cpp (Summon* scan)

### [gameobject_spawn] GobCenterSpire (entry 236692) has no gameobject rows and is never passed to SummonGameObject() in tanaan_jungle.cpp

- Subject: gameobject `236692` (faction: n/a)
- Evidence: No static spawn found in gameobject, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: gameobject, tanaan_jungle.cpp (Summon* scan)

### [gameobject_spawn] GobRingOfFire (entry 500003) has no gameobject rows and is never passed to SummonGameObject() in tanaan_jungle.cpp

- Subject: gameobject `500003` (faction: n/a)
- Evidence: No static spawn found in gameobject, and this entry does not appear as a Summon...() argument anywhere in tanaan_jungle.cpp either - a designed content entity that can never actually appear in the world would look exactly like this. Could also be summoned from a different file (Custom scripts, SmartAI) not scanned by this tool - likely, not verified.
- Source refs: gameobject, tanaan_jungle.cpp (Summon* scan)

### [creature_duplicate_spawn] entry 81990 on map 1265: 8 spawn rows (guids 1384954, 1455698, 10123211, 10123381, 10123551, 10123721, 10123891, 10124061) within 1.0 units of each other (max spread 0.00) - likely duplicate spawns

- Subject: creature `81990` (faction: n/a)
- Evidence: 8 creature rows for entry 81990 on map 1265 are mutually within 1.0 units - the same class of issue as the Cost of War Khadgar/Thrall/Cordana/Maraad duplication already fixed in this repo's commit history. Likely rather than verified: closely-clustered spawns of the same entry can be intentional (e.g. a tight formation), so this needs a human to confirm before any row is removed. If confirmed, the proposed fix keeps the lowest guid (1384954) and removes the rest (1455698, 10123211, 10123381, 10123551, 10123721, 10123891, 10124061).
- Source refs: creature.guid=1384954, creature.guid=1455698, creature.guid=10123211, creature.guid=10123381, creature.guid=10123551, creature.guid=10123721, creature.guid=10123891, creature.guid=10124061

### [creature_duplicate_spawn] entry 81999 on map 1265: 2 spawn rows (guids 1383671, 1385452) within 1.0 units of each other (max spread 0.00) - likely duplicate spawns

- Subject: creature `81999` (faction: n/a)
- Evidence: 2 creature rows for entry 81999 on map 1265 are mutually within 1.0 units - the same class of issue as the Cost of War Khadgar/Thrall/Cordana/Maraad duplication already fixed in this repo's commit history. Likely rather than verified: closely-clustered spawns of the same entry can be intentional (e.g. a tight formation), so this needs a human to confirm before any row is removed. If confirmed, the proposed fix keeps the lowest guid (1383671) and removes the rest (1385452).
- Source refs: creature.guid=1383671, creature.guid=1385452

### [creature_duplicate_spawn] entry 82057 on map 1265: 2 spawn rows (guids 610112004, 610112006) within 1.0 units of each other (max spread 0.00) - likely duplicate spawns

- Subject: creature `82057` (faction: n/a)
- Evidence: 2 creature rows for entry 82057 on map 1265 are mutually within 1.0 units - the same class of issue as the Cost of War Khadgar/Thrall/Cordana/Maraad duplication already fixed in this repo's commit history. Likely rather than verified: closely-clustered spawns of the same entry can be intentional (e.g. a tight formation), so this needs a human to confirm before any row is removed. If confirmed, the proposed fix keeps the lowest guid (610112004) and removes the rest (610112006).
- Source refs: creature.guid=610112004, creature.guid=610112006

### [creature_duplicate_spawn] entry 82057 on map 1265: 2 spawn rows (guids 610111997, 610112001) within 1.0 units of each other (max spread 0.00) - likely duplicate spawns

- Subject: creature `82057` (faction: n/a)
- Evidence: 2 creature rows for entry 82057 on map 1265 are mutually within 1.0 units - the same class of issue as the Cost of War Khadgar/Thrall/Cordana/Maraad duplication already fixed in this repo's commit history. Likely rather than verified: closely-clustered spawns of the same entry can be intentional (e.g. a tight formation), so this needs a human to confirm before any row is removed. If confirmed, the proposed fix keeps the lowest guid (610111997) and removes the rest (610112001).
- Source refs: creature.guid=610111997, creature.guid=610112001

## UNRESOLVED (13)

### [quest_faction_requirement] QuestBledDryHorde (quest 34421, 'Bled Dry') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34421` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34421), tanaan_jungle.h:QuestBledDryHorde

### [quest_faction_requirement] QuestAPotentialAllyHorde (quest 34427, 'A Potential Ally') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34427` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34427), tanaan_jungle.h:QuestAPotentialAllyHorde

### [quest_faction_requirement] QuestMastersOfShadowAlly (quest 34431, 'Masters of Shadow') is named as alliance-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34431` (faction: alliance)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34431), tanaan_jungle.h:QuestMastersOfShadowAlly

### [quest_faction_requirement] QuestKeliDanTheBreakerAlly (quest 34436, 'Keli'dan the Breaker') is named as alliance-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34436` (faction: alliance)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34436), tanaan_jungle.h:QuestKeliDanTheBreakerAlly

### [quest_faction_requirement] QuestTheHomeStretchHorde (quest 34446, 'The Home Stretch') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34446` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34446), tanaan_jungle.h:QuestTheHomeStretchHorde

### [quest_faction_requirement] QuestAPotentialAlly (quest 34478, 'A Potential Ally') is named as alliance-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34478` (faction: alliance)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34478), tanaan_jungle.h:QuestAPotentialAlly

### [quest_faction_requirement] QuestMastersOfShadowHorde (quest 34737, 'Masters of Shadow') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34737` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34737), tanaan_jungle.h:QuestMastersOfShadowHorde

### [quest_faction_requirement] QuestYrelHorde (quest 34740, 'Yrel') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34740` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34740), tanaan_jungle.h:QuestYrelHorde

### [quest_faction_requirement] QuestKeliDanTheBreakerHorde (quest 34741, 'Keli'dan the Breaker') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `34741` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=34741), tanaan_jungle.h:QuestKeliDanTheBreakerHorde

### [quest_faction_requirement] QuestBledDryAlly (quest 35240, 'Bled Dry') is named as alliance-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `35240` (faction: alliance)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=35240), tanaan_jungle.h:QuestBledDryAlly

### [quest_faction_requirement] QuestVengeanceForTheFallenAlly (quest 35241, 'Vengeance for the Fallen') is named as alliance-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `35241` (faction: alliance)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=35241), tanaan_jungle.h:QuestVengeanceForTheFallenAlly

### [quest_faction_requirement] QuestVengeanceForTheFallenHorde (quest 35242, 'Vengeance for the Fallen') is named as horde-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `35242` (faction: horde)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=35242), tanaan_jungle.h:QuestVengeanceForTheFallenHorde

### [quest_faction_requirement] QuestTheHomeStretchAlly (quest 35884, 'The Home Stretch') is named as alliance-only but quest_template.RequiredTeam = -1 (no restriction)

- Subject: quest `35884` (faction: alliance)
- Evidence: This does not by itself mean the quest is reachable by the wrong faction - availability may instead be correctly enforced by phase-gating the NPC that offers it (verified elsewhere in this fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md section 2), or by a code-side GetTeamId() check before an AddQuest() call. Distinguishing those requires tracing this specific quest's grant path in tanaan_jungle.cpp, which this automated pass does not do per-quest - flagged for manual review, not asserted as broken.
- Source refs: quest_template.RequiredTeam (Id=35884), tanaan_jungle.h:QuestTheHomeStretchAlly

## NO_ISSUE_FOUND (6)

### [phase_bit_overlap] Phase bit 0x4 is shared by: PhaseChoGall, PhaseCaveLastRock

- Subject: phase_bit `0x4` (faction: n/a)
- Evidence: This reuse is explicitly documented with an 'Also PhaseX' comment in tanaan_jungle.h - two names for the same bit, intentional aliasing.
- Source refs: tanaan_jungle.h (PhaseChoGall, PhaseCaveLastRock = 0x4)

### [phase_bit_overlap] Phase bit 0x8 is shared by: PhaseTeronGor, PhaseFinalePhase

- Subject: phase_bit `0x8` (faction: n/a)
- Evidence: This reuse is explicitly documented with an 'Also PhaseX' comment in tanaan_jungle.h - two names for the same bit, intentional aliasing.
- Source refs: tanaan_jungle.h (PhaseTeronGor, PhaseFinalePhase = 0x8)

### [phase_bit_overlap] Phase bit 0x80 is shared by: PhaseEasternCageAlly, PhaseQuestGiversAlly

- Subject: phase_bit `0x80` (faction: n/a)
- Evidence: This reuse is explicitly documented with an 'Also PhaseX' comment in tanaan_jungle.h - two names for the same bit, intentional aliasing.
- Source refs: tanaan_jungle.h (PhaseEasternCageAlly, PhaseQuestGiversAlly = 0x80)

### [phase_bit_overlap] Phase bit 0x200 is shared by: PhaseEasternCageHorde, PhaseQuestGiversHorde

- Subject: phase_bit `0x200` (faction: n/a)
- Evidence: This reuse is explicitly documented with an 'Also PhaseX' comment in tanaan_jungle.h - two names for the same bit, intentional aliasing.
- Source refs: tanaan_jungle.h (PhaseEasternCageHorde, PhaseQuestGiversHorde = 0x200)

### [phase_bit_overlap] Phase bit 0x200000 is shared by: PhaseRocks, PhaseCaveGroup

- Subject: phase_bit `0x200000` (faction: n/a)
- Evidence: This reuse is explicitly documented with an 'Also PhaseX' comment in tanaan_jungle.h - two names for the same bit, intentional aliasing.
- Source refs: tanaan_jungle.h (PhaseRocks, PhaseCaveGroup = 0x200000)

### [phase_bit_overlap] Phase bit 0x2000000 is shared by: PhaseGroupPool, PhasePoolMobs

- Subject: phase_bit `0x2000000` (faction: n/a)
- Evidence: This reuse is explicitly documented with an 'Also PhaseX' comment in tanaan_jungle.h - two names for the same bit, intentional aliasing.
- Source refs: tanaan_jungle.h (PhaseGroupPool, PhasePoolMobs = 0x2000000)

