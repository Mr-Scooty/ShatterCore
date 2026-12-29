-- Lost City of the Tol'vir. Four wind-tunnel endpoints were below the platform.
-- Retain the original heroic spawns and use the platform height at each normal pad.
DELETE FROM `creature` WHERE `map` = 755 AND `id` = 48097 AND `guid` BETWEEN 9105000 AND 9105003;
UPDATE `creature` SET `spawnMask` = 2 WHERE `map` = 755 AND `id` = 48097 AND `guid` IN (339651,339652,339658,339660);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT pads.`guid`,c.`id`,c.`map`,c.`zoneId`,c.`areaId`,1,c.`PhaseId`,c.`position_x`,c.`position_y`,pads.`height`,c.`orientation`,c.`spawntimesecs`
FROM `creature` c JOIN (
    SELECT 339651 AS `original`,9105000 AS `guid`,35.711 AS `height` UNION ALL
    SELECT 339652,9105001,35.409 UNION ALL
    SELECT 339658,9105002,35.417 UNION ALL
    SELECT 339660,9105003,35.588
) pads ON c.`guid` = pads.`original` WHERE c.`map` = 755 AND c.`id` = 48097;
