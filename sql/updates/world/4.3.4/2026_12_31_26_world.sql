-- Use the instance's saved encounter states for the four bosses. Their
-- ordinary two-hour respawn must not reopen a kill during the weekly lockout.
-- Well of Eternity already uses groups 476 and 477 (2026_12_31_22_world.sql).
SET @CONCLAVE := 478;
SET @ALAKIR := 479;

START TRANSACTION;

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=754 AND `spawnGroupId` IN (@CONCLAVE,@ALAKIR);
DELETE FROM `spawn_group` WHERE `groupId` IN (@CONCLAVE,@ALAKIR) AND `spawnType`=0 AND `spawnId` IN (340393,340395,340396,340397);
DELETE FROM `spawn_group_template` WHERE `groupId` IN (@CONCLAVE,@ALAKIR) AND `groupName` LIKE 'Throne of the Four Winds - %';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(@CONCLAVE,'Throne of the Four Winds - Conclave of Wind',4),
(@ALAKIR,'Throne of the Four Winds - Al''Akir',4);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(@CONCLAVE,0,340395),(@CONCLAVE,0,340396),(@CONCLAVE,0,340397),(@ALAKIR,0,340393);

-- Spawn while NOT_STARTED, IN_PROGRESS or FAIL, including a new pull after a wipe.
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(754,0,7,@CONCLAVE,1),(754,1,7,@ALAKIR,1);

COMMIT;
