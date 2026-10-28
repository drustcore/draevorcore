--
-- Rollback of 2026_10_28_01_world_garrison_shipyard_commands.sql
--

DELETE FROM `command` WHERE `name` IN ('shipyard', 'shipyard info', 'shipyard open', 'shipyard create', 'shipyard finish',
                                       'shipyard missions', 'shipyard upgrade', 'shipyard spawn');
