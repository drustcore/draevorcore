-- Frostfire Ridge - At the End of Your Rope (34070): "Use the Barbed Harpoon to unseat and kill 5 Thunderlord
-- Sky Riders". The 21 Sky Riders (77111) fly around on their own with UNIT_FLAG_NOT_SELECTABLE (0x02000000)
-- on the template and on every spawn, so the harpoon (item 109082 -> spell 156304 "Spear Throw", aura dummy
-- on the target, 100 yd) could never be aimed at them, and nothing in the DB or source reacted to the spear.
-- uwow carries the riders as accessories of vehicle 77122 and handles the spear in its own C++, which this
-- source doesn't have. New spell script spell_quest_frostfire_ridge_spear_throw (frostfire_ridge.cpp): the
-- hit rider stops flying, drops to the ground and attacks the thrower; the kill gives the normal credit.
-- Riders become selectable (keeping UNIT_FLAG 0x8000); they can therefore also be shot down without the
-- harpoon.
UPDATE `creature_template` SET `unit_flags`=`unit_flags`&~0x02000000 WHERE `entry`=77111;
UPDATE `creature` SET `unit_flags`=`unit_flags`&~0x02000000 WHERE `id`=77111;

DELETE FROM `spell_script_names` WHERE `spell_id`=156304;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(156304,'spell_quest_frostfire_ridge_spear_throw');
