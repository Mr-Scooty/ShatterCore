-- Oafguard already protects Helix until the Lumbering Oaf dies.
UPDATE `creature_template` SET `StaticFlags` = `StaticFlags` & ~0x8 WHERE `entry` = 48940;

-- Reuse the mine rats' positions at the log for each heroic Oaf Smash.
DELETE FROM `creature_summon_groups` WHERE `summonerId` = 47296 AND `summonerType` = 0 AND `groupId` = 0;
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`)
SELECT 47296, 0, 0, `id`, `position_x`, `position_y`, `position_z`, `orientation`, 2, 15000
FROM `creature` WHERE `map` = 36 AND `id` = 51462 AND `guid` BETWEEN 376202 AND 376210;
UPDATE `creature` SET `spawnMask` = 1 WHERE `map` = 36 AND `id` = 51462 AND `guid` BETWEEN 376202 AND 376210;
