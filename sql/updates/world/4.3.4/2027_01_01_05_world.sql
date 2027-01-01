-- Bastion of Twilight. Suppress permanent boss spawns in completed encounters.
-- The Ascendant Council controller already checks its lockout before summoning.
START TRANSACTION;

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=671 AND `spawnGroupId` IN (484,485,486);
DELETE FROM `spawn_group` WHERE `groupId` IN (484,485,486) AND `spawnType`=0 AND
    `spawnId` IN (SELECT `guid` FROM `creature` WHERE `map`=671 AND `id` IN (44600,45992,45993,46147,46304,43324));
DELETE FROM `spawn_group_template` WHERE `groupId` IN (484,485,486) AND `groupName` LIKE 'Bastion of Twilight - %';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(484,'Bastion of Twilight - Halfus Wyrmbreaker',4),
(485,'Bastion of Twilight - Theralion and Valiona',4),
(486,'Bastion of Twilight - Cho''gall',4);

INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`)
SELECT CASE `id` WHEN 44600 THEN 484 WHEN 43324 THEN 486 ELSE 485 END,0,`guid`
FROM `creature` WHERE `map`=671 AND `id` IN (44600,45992,45993,46147,46304,43324);

-- Allow NOT_STARTED, IN_PROGRESS and FAIL. The drakes and cage belong to Halfus' own group.
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(671,0,7,484,1),(671,1,7,485,1),(671,3,7,486,1);

COMMIT;
