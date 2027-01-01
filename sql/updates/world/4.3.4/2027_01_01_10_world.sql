-- Baradin Hold, map 757. Each wing can be completed independently.
START TRANSACTION;

-- Restore Occu'thar's cell door at its original 4.3.4 spawn. The GUID from
-- the old import has since been reused by a different map.
INSERT INTO `gameobject` (`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT 208953,757,5600,5600,3,169,269.7156,1471.048,179.9434,3.141593,1,-0.00000004371139,7200,255,0
WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `map`=757 AND `id`=208953);

-- Leave the existing Disciple of Hate group independent of the bosses.
DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=757 AND `spawnGroupId` IN (488,489,490);
DELETE FROM `spawn_group` WHERE `groupId` IN (488,489,490) AND `spawnType`=0 AND
    `spawnId` IN (SELECT `guid` FROM `creature` WHERE `map`=757 AND `id` IN (47120,52363,55869));
DELETE FROM `spawn_group_template` WHERE `groupId` IN (488,489,490) AND `groupName` LIKE 'Baradin Hold - %';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(488,'Baradin Hold - Argaloth',4),
(489,'Baradin Hold - Occu''thar',4),
(490,'Baradin Hold - Alizabal',4);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`)
SELECT CASE `id` WHEN 47120 THEN 488 WHEN 52363 THEN 489 ELSE 490 END,0,`guid`
FROM `creature` WHERE `map`=757 AND `id` IN (47120,52363,55869);
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(757,0,7,488,1),(757,1,7,489,1),(757,2,7,490,1);

COMMIT;
