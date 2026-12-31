-- Use the instance's saved encounter states for the four bosses. Their
-- ordinary two-hour respawn must not reopen a kill during the weekly lockout.
DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=754 AND `spawnGroupId` IN (476,477);
DELETE FROM `spawn_group` WHERE `groupId` IN (476,477) AND `spawnType`=0 AND `spawnId` IN (340393,340395,340396,340397);
DELETE FROM `spawn_group_template` WHERE `groupId` IN (476,477) AND `groupName` LIKE 'Throne of the Four Winds - %';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(476,'Throne of the Four Winds - Conclave of Wind',4),
(477,'Throne of the Four Winds - Al''Akir',4);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(476,0,340395),(476,0,340396),(476,0,340397),(477,0,340393);

-- Spawn while NOT_STARTED, IN_PROGRESS or FAIL, including a new pull after a wipe.
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(754,0,7,476,1),(754,1,7,477,1);
