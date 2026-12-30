-- Horatio issues three of the Alliance assignments over the communicator.
DELETE FROM `creature_queststarter` WHERE `id`=46612 AND `quest` IN (27758,27781,27785);
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (6350,6353,6361);
INSERT INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES
(6350,'at_deadmines_the_carpenter'),
(6353,'at_deadmines_the_machination'),
(6361,'at_deadmines_the_admiral');

-- Quest turn-ins on the Defias Juggernaut. Wait for Vanessa on heroic.
-- Deck positions use the 4.3.4 guide coordinates on dungeon floor 2 and VMAP heights.
DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=36 AND `spawnGroupId` BETWEEN 472 AND 475;
DELETE FROM `spawn_group` WHERE `groupId` BETWEEN 472 AND 475 AND `spawnType`=0 AND `spawnId` BETWEEN 9106200 AND 9106207;
DELETE FROM `spawn_group_template` WHERE `groupId` BETWEEN 472 AND 475;
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(472,'The Deadmines - Alliance on deck (Normal)',4),
(473,'The Deadmines - Horde on deck (Normal)',4),
(474,'The Deadmines - Alliance on deck (Heroic)',4),
(475,'The Deadmines - Horde on deck (Heroic)',4);

DELETE FROM `creature` WHERE `guid` BETWEEN 9106200 AND 9106207 AND `map`=36 AND `id` IN (46612,46906,46902,46889);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`,`curmana`)
SELECT p.guid,c.id,36,1581,1582,p.difficulty,c.PhaseId,c.modelid,c.equipment_id,p.x,p.y,p.z,p.o,c.spawntimesecs,c.curhealth,c.curmana
FROM `creature` c JOIN (
    SELECT 376229 AS sourceGuid,9106200 AS guid,1 AS difficulty,-63.812 AS x,-821.409 AS y,41.2 AS z,3.04 AS o
    UNION ALL SELECT 376077,9106201,1,-66.807,-805.433,40.938,4.08
    UNION ALL SELECT 376070,9106202,1,-63.146,-823.906,41.27,2.9
    UNION ALL SELECT 376072,9106203,1,-67.473,-837.885,40.916,2.14
    UNION ALL SELECT 376229,9106204,2,-63.812,-821.409,41.2,3.04
    UNION ALL SELECT 376077,9106205,2,-66.807,-805.433,40.938,4.08
    UNION ALL SELECT 376070,9106206,2,-63.146,-823.906,41.27,2.9
    UNION ALL SELECT 376072,9106207,2,-67.473,-837.885,40.916,2.14
) p ON c.guid=p.sourceGuid AND c.map=36;

INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(472,0,9106200),(473,0,9106201),(473,0,9106202),(473,0,9106203),
(474,0,9106204),(475,0,9106205),(475,0,9106206),(475,0,9106207);
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(36,4,8,472,5),(36,4,8,473,9),
(36,5,8,474,5),(36,5,8,475,9);
