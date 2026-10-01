"""Read-only re-audit of the 2026-09-25 garrison fixes (Frostwall client crash, Durotan flood, quest reward window,
vanishing garrison buildings, Bron Skyhorn quest flights,
Rokhan '?', profession building credit, currency objectives, Fjks tier 3 quest, Farseer's Rock NPCs above ground).
Usage (repo root): python tools/garrison_audit/fix_2026_09_25/reaudit_fix_items.py <mysql cnf>"""
import os, re, subprocess, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "heights"))
from terrain_height import height  # noqa: E402

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    return [l.split("\t") for l in out.stdout.splitlines()]


def src(p):
    return open(p, encoding="utf-8", errors="replace").read()


COND = ("SELECT SourceGroup, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, NegativeCondition "
        "FROM {db}.conditions WHERE SourceTypeOrReferenceId = 22 AND SourceEntry = 74808 ORDER BY ConditionTypeOrReference")
EXPECTED = [["1", "0", "0", "28", "0", "34380", "0", "0"], ["1", "0", "0", "29", "0", "76557", "100", "1"]]

UD = src("src/server/game/Entities/Object/Updates/UpdateData.cpp")
UDH = src("src/server/game/Entities/Object/Updates/UpdateData.h")
GN = src("src/server/game/Grids/Notifiers/GridNotifiers.cpp")
WS = src("src/server/game/Server/WorldSocket.cpp")
GD = src("src/server/game/Entities/Creature/GossipDef.cpp")
send_to_self = GN[GN.index("void VisibleNotifier::SendToSelf()"):GN.index("void VisibleChangesNotifier::Visit")]
request_items = GD[GD.index("void PlayerMenu::SendQuestGiverRequestItems"):GD.index("ByteBuffer l_RequiredItemData;")]

checks = [
    ("G12", "Thrall 74808 SmartAI event 0 gated: 34380 complete + no Durotan 76557 within 100 yd",
     q(COND.format(db="draenorcore_world")) == EXPECTED),
    ("G12", "same two conditions as uwow (reference)", q(COND.format(db="uwow")) == EXPECTED),
    ("G12", "Thrall rule itself unchanged (OOC LOS 10 yd -> invoker cast 154500)",
     q("SELECT event_type, event_param1, event_param2, action_type, action_param1, target_type FROM draenorcore_world.smart_scripts "
       "WHERE entryorguid = 74808 AND source_type = 0") == [["10", "1", "10", "85", "154500", "7"]]),
    ("C1", "UpdateData records block ends and can split (BuildPackets, 256 KB of data per packet)",
     "m_blockEnds.push_back(m_data.wpos());" in UD and "bool UpdateData::BuildPackets(std::list<WorldPacket>& p_Packets)" in UD
     and "static uint32 const MaxPacketDataSize = 256 * 1024;" in UD and "m_blockEnds.clear();" in UD
     and "m_blockEnds(std::move(right.m_blockEnds))" in UDH),
    ("C1", "out-of-range GUIDs only in the first part", "l_Start == 0, m_data.contents() + l_Start" in UD),
    ("C1", "visibility update (login / teleport) sends through BuildPackets",
     "i_data.BuildPackets(l_Packets)" in send_to_self and "i_data.BuildPacket(&packet)" not in send_to_self),
    ("C2", "WorldSocket drops (and logs) packets over the 19-bit header size instead of desyncing the client",
     re.search(r"m_Crypt\.IsInitialized\(\) && pkt->size\(\) > 0x7FFFF\)", WS) is not None
     and WS.index("pkt->size() > 0x7FFFF") < WS.index("ServerPktHeader header(")),
    ("Q1", "quest without progress text: reward window only when the quest can be completed",
     "else if (canComplete)\n\t{\n\t\tSendQuestGiverOfferReward" in request_items.replace("\r\n", "\n")
     and "else {\n\t\tSendQuestGiverOfferReward" not in request_items.replace("\r\n", "\n")),
    ("G13", "Back to Work (34375) casts no spell on reward (uwow, world, MCP local_wod_export: none)",
     q("SELECT RewardSpell, RewardSpellCast, SourceSpellId FROM draenorcore_world.quest_template WHERE Id = 34375") == [["0", "0", "0"]]),
    ("G13", "no character keeps the stray phase aura 55857 (or its effect rows)",
     q("SELECT COUNT(*) FROM draenorcore_characters.character_aura WHERE spell = 55857") == [["0"]]
     and q("SELECT COUNT(*) FROM draenorcore_characters.character_aura_effect e LEFT JOIN draenorcore_characters.character_aura a "
           "ON a.guid = e.guid AND a.slot = e.slot WHERE a.guid IS NULL") == [["0"]]),
    ("G14", "Bron Skyhorn 79407 uses gossip menu 42010 with the flight map + Talador/Ashran/Nagrand options (uwow + LegionCore dump)",
     q("SELECT gossip_menu_id FROM draenorcore_world.creature_template WHERE entry = 79407") == [["42010"]]
     and q("SELECT id, option_id, npc_option_npcflag FROM draenorcore_world.gossip_menu_option WHERE menu_id = 42010 ORDER BY id")
         == [["0", "4", "8192"], ["1", "1", "1"], ["2", "1", "1"], ["3", "1", "1"]]),
    ("G14", "option conditions as in uwow (Nagrand: 34794 or 36952 complete)",
     q("SELECT SourceEntry, ElseGroup, ConditionTypeOrReference, ConditionValue1 FROM draenorcore_world.conditions "
       "WHERE SourceTypeOrReferenceId = 15 AND SourceGroup = 42010 ORDER BY SourceEntry, ElseGroup")
     == q("SELECT SourceEntry, ElseGroup, ConditionTypeOrReference, ConditionValue1 FROM uwow.conditions "
          "WHERE SourceTypeOrReferenceId = 15 AND SourceGroup = 42010 AND SourceEntry <= 3 ORDER BY SourceEntry, ElseGroup")),
    ("G14", "each quest option has its taxi spell (1 -> 164201, 2 -> 172428, 3 -> 164317); gossip-hello credit kept",
     q("SELECT event_param2, action_param1 FROM draenorcore_world.smart_scripts WHERE entryorguid = 79407 AND source_type = 0 "
       "AND event_type = 62 AND event_param1 = 42010 AND event_param2 <= 3 ORDER BY event_param2")
     == [["1", "164201"], ["2", "172428"], ["3", "164317"]]
     and q("SELECT COUNT(*) FROM draenorcore_world.smart_scripts WHERE entryorguid = 79407 AND source_type = 0 AND event_type = 64 AND action_type = 33") == [["1"]]),
    ("G15", "questgiver status: an unaccepted auto-complete quest only gives the '?' at an NPC that also starts it (Rokhan / News from Spires of Arak)",
     "quest->IsAutoComplete() && questgiver->hasQuest(quest_id) && player->CanTakeQuest(quest, false)" in src("src/server/game/Handlers/QuestHandler.cpp")),
    ("G16", "Building for Professions credit also in the level 2 / 3 site scripts (Horde 42282, Alliance 37435)",
     all("QuestObjectiveSatisfy(%d, 1, QUEST_OBJECTIVE_TYPE_CRITERIA_TREE" % c in src("src/server/scripts/Draenor/Garrison/Sites/Garrison%s.cpp" % f)
         for f, c in (("HordeLevel2", 42282), ("HordeLevel3", 42282), ("AllianceLevel2", 37435), ("AllianceLevel3", 37435)))),
    ("G17", "currency objective types 16 (have, only rises) and 17 (obtain) updated on currency change and on accept",
     "void Player::UpdateCurrencyQuestObjectives(uint32 p_CurrencyID, int32 p_Gained)" in src("src/server/game/Entities/Player/Player.cpp")
     and "UpdateCurrencyQuestObjectives(p_CurrencyID, l_NewTotalCount - int32(l_OldTotalCount));" in src("src/server/game/Entities/Player/Player.cpp")
     and "UpdateCurrencyQuestObjectives(l_Objective.ObjectID, 0);" in src("src/server/game/Entities/Player/Player.cpp")),
    ("G18", "Fjks has My Very Own Fortress (36614) in the log again, not rewarded",
     q("SELECT status FROM draenorcore_characters.character_queststatus WHERE guid = 73 AND quest = 36614") in ([["3"]], [["1"]])
     or q("SELECT COUNT(*) FROM draenorcore_characters.character_garrison WHERE character_guid = 73 AND level = 3") == [["1"]]),
    ("G19", "spell-cast quest flight paths (source node == destination node) are checked against the path's first waypoint",
     "if (!npc && nodes.size() == 2 && nodes[0] == nodes[1])" in src("src/server/game/Entities/Player/Player.cpp")
     and "TaxiPathNodeEntry const* l_FirstWaypoint = sTaxiPathNodesByPath[l_QuestPathID][0];" in src("src/server/game/Entities/Player/Player.cpp")),
    ("G20", "Farseer's Rock: Flaming Goren spawn ignores NPCs (IMMUNE_TO_NPC) so it no longer fights Draka; Draka / Drek'Thar unchanged",
     q("SELECT guid, unit_flags FROM draenorcore_world.creature WHERE guid IN (610111971, 610111972, 610111973) ORDER BY guid")
     == [["610111971", "0"], ["610111972", "512"], ["610111973", "0"]]),
    ("G21", "Farseer's Rock: Draka / Drek'Thar / Goren stand on the ground (-0.05 to +1 yd from the .map terrain), Draka and Drek'Thar in area 6871",
     all(-0.05 <= float(z) - height(1116, float(x), float(y)) <= 1.0
         for x, y, z, a in q("SELECT position_x, position_y, position_z, areaId FROM draenorcore_world.creature WHERE guid IN (610111971, 610111972, 610111973)"))
     and q("SELECT guid, areaId FROM draenorcore_world.creature WHERE guid IN (610111971, 610111973) ORDER BY guid")
     == [["610111971", "6871"], ["610111973", "6871"]]),
]
ok = 0
for tag, text, res in checks:
    ok += bool(res)
    print(f"[{'PASS' if res else 'FAIL'}] {tag:4} {text}")
print(f"\n{ok}/{len(checks)} pass")
