# proposal_0007 was reverted - do not re-apply

`proposal_0007_requiredraces_swap.sql` (applied 2026-09-23 21:55) was reverted by
`sql/update/world/2026_09_23_08_world_tanaan_vengeance_for_the_fallen_races_restore.sql`.

The labels it relied on were themselves swapped: the enum names in `tanaan_jungle.h`
and the class comments of `npc_tanaan_ashka` / `npc_tanaan_rephuura`. The quest data says:

- 35241: "the grieving orc", ender Thrall, next quest is Horde 35005 → **Horde**
- 35242: "the grieving draenei", ender Vindicator Maraad → **Alliance**

The enum names and comments are corrected in the source.
Details: `tools/tanaan_audit/fix_2026_09_23/FIX_REPORT.md`.
