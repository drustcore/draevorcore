--
-- Garrison shipyard - help text and security (3 = administrator) of the .shipyard GM commands
-- (src/server/scripts/Commands/cs_garrison.cpp). Without these rows the commands work, .help just has no text.
--
-- Idempotent. Rollback: 2026_10_28_01_world_garrison_shipyard_commands_rollback.sql
--

DELETE FROM `command` WHERE `name` IN ('shipyard', 'shipyard info', 'shipyard open', 'shipyard create', 'shipyard finish',
                                       'shipyard missions', 'shipyard upgrade', 'shipyard spawn');
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('shipyard',          3, 'Syntax: .shipyard $subcommand\r\nGarrison shipyard tools: info, open, create, finish, missions, upgrade, spawn. They act on the selected player, or on yourself.'),
('shipyard info',     3, 'Syntax: .shipyard info\r\nShows the shipyard level, ships, ships being built, free docks, naval missions, oil, and the ships the faction can order.'),
('shipyard open',     3, 'Syntax: .shipyard open\r\nSame as .shipyard info.'),
('shipyard create',   3, 'Syntax: .shipyard create\r\nGives the shipyard (level 3 garrison needed) with two starter ships, 500 oil and naval missions.'),
('shipyard finish',   3, 'Syntax: .shipyard finish\r\nFinishes every ship under construction; the ships are delivered within a few seconds.'),
('shipyard missions', 3, 'Syntax: .shipyard missions\r\nRefills the naval missions of the Fleet Command Table now.'),
('shipyard upgrade',  3, 'Syntax: .shipyard upgrade\r\nUpgrades the shipyard to the next level for free, if the client data has one (GarrBuilding type 9, see the startup log).'),
('shipyard spawn',    3, 'Syntax: .shipyard spawn [all|table|foreman] [force]\r\nStand on the docks of a shipyard (map 1473 Alliance / 1474 Horde). Places the Fleet Command Table (94399) at your position and/or the faction shipyard foreman (93822 / 94789) 3 yards to your right, saved in the world database for every shipyard of that faction. "force" adds them even if one is already spawned.');
