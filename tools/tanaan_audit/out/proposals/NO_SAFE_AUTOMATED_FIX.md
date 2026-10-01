# Findings with no automated fix proposal

Every finding below is VERIFIED_DEFECT or LIKELY_DEFECT but does not fall into this tool's one currently-implemented automatable category (duplicate spawn removal). Each requires a human decision about intent before any change can be proposed - see docs/TANAAN_BULK_FIX_WORKFLOW.md for why (e.g. a missing creature_template row could be a typo'd entry ID or genuinely unfinished content; this tool cannot tell which, and inventing a corrected ID would violate the 'never invent IDs' requirement this project is built around).

- **[quest_objectives]** QuestCostOfWar (quest 34420, 'The Cost of War') has no quest_template_objective rows (severity: LIKELY_DEFECT)
- **[quest_objectives]** QuestGaNarOfTheFrostwolf (quest 34442, 'Ga'nar of the Frostwolf') has no quest_template_objective rows (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcFelguard (entry 42874) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_scriptname]** NpcThrallTanaanBoats (entry 78553) has ScriptName='npc_thrall_tanaan_boats' with no matching registered script found in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcIronGrunt (entry 78883) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcArchmageKhadgarSum (entry 80244) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcShadowRitualist (entry 81711) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcCannonTurret (entry 86690) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcGunTurret (entry 86691) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_spawn]** NpcBlackRockTrigger (entry 300005) has no creature rows and is never passed to SummonCreature() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[creature_exists]** NpcAriokVanguard (entry 785560) has no creature_template row (severity: VERIFIED_DEFECT)
- **[creature_exists]** NpcHaomi (entry 827810) has no creature_template row (severity: VERIFIED_DEFECT)
- **[gameobject_spawn]** GobSouthSpire (entry 236691) has no gameobject rows and is never passed to SummonGameObject() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[gameobject_spawn]** GobCenterSpire (entry 236692) has no gameobject rows and is never passed to SummonGameObject() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
- **[gameobject_spawn]** GobRingOfFire (entry 500003) has no gameobject rows and is never passed to SummonGameObject() in tanaan_jungle.cpp (severity: LIKELY_DEFECT)
