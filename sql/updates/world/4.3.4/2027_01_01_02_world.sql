-- Blackwing Descent. Keep weekly kills despawned when the instance unloads or
-- an ordinary creature respawn timer elapses. Atramedes and Nefarian are summons.
START TRANSACTION;

UPDATE `spawn_group_template` SET `groupName`='Blackwing Descent - Dwarven Spirits Right' WHERE `groupId`=436 AND `groupName`='Blackwing Descent - Dwarven Spirits Left';

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=669 AND `spawnGroupId` IN (480,481,482,483);
DELETE FROM `spawn_group` WHERE `groupId` IN (480,481,482,483) AND `spawnType`=0 AND `spawnId` IN (250051,250047,250113,250111,250112);
DELETE FROM `spawn_group_template` WHERE `groupId` IN (480,481,482,483) AND `groupName` LIKE 'Blackwing Descent - %';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(480,'Blackwing Descent - Magmaw',4),
(481,'Blackwing Descent - Omnotron Defense System',4),
(482,'Blackwing Descent - Chimaeron and Bile-O-Tron 800',4),
(483,'Blackwing Descent - Maloriak',4);

INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(480,0,250051),(481,0,250047),(482,0,250113),(482,0,250111),(483,0,250112);

-- Allow NOT_STARTED, IN_PROGRESS and FAIL.
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(669,0,7,480,1),(669,1,7,481,1),(669,2,7,482,1),(669,4,7,483,1);

COMMIT;
