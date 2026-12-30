-- Chapter II, New Avalon. Gate placements and patrols from Rocco Silipo's
-- AzerothCore corrections f9cbfcbe6 and 80eadde93, adapted to ShatterCore GUIDs.
-- Remove the six extra gate spawns, including the marksman on the ghoul landing point.
DELETE a FROM `creature_addon` a JOIN `creature` c ON c.`guid` = a.`guid`
WHERE c.`map` = 609 AND c.`PhaseId` = 171 AND c.`id` = 28610 AND c.`guid` IN (130010, 130012, 130016, 130029, 130030, 130033);
DELETE FROM `creature` WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28610 AND `guid` IN (130010, 130012, 130016, 130029, 130030, 130033);

-- Space the sentries out along the two walls instead of stacking them behind the breaches.
UPDATE `creature` SET `position_x` = 1807.15, `position_y` = -5984.17, `position_z` = 116.08, `orientation` = 1.5276 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28936 AND `guid` = 129641;
UPDATE `creature` SET `position_x` = 1831.41, `position_y` = -5949.47, `position_z` = 116.00, `orientation` = 0.4477 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28936 AND `guid` = 129642;
UPDATE `creature` SET `position_x` = 1760.93, `position_y` = -5819.50, `position_z` = 116.11, `orientation` = 0.0865 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28936 AND `guid` = 129645;
UPDATE `creature` SET `position_x` = 1805.73, `position_y` = -5937.30, `position_z` = 115.72, `orientation` = 0.3613 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28939 AND `guid` = 129671;
UPDATE `creature` SET `position_x` = 1802.79, `position_y` = -5914.66, `position_z` = 116.15, `orientation` = 6.0555 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28610 AND `guid` = 130017;
UPDATE `creature` SET `position_x` = 1780.02, `position_y` = -5797.99, `position_z` = 115.79, `orientation` = 0.06693 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28610 AND `guid` = 130018;
UPDATE `creature` SET `position_x` = 1774.23, `position_y` = -5778.09, `position_z` = 116.67, `orientation` = 5.10919, `wander_distance` = 5, `MovementType` = 1 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28610 AND `guid` = 130019;
UPDATE `creature` SET `position_x` = 1813.46, `position_y` = -5798.06, `position_z` = 116.06, `orientation` = 6.15145 WHERE `map` = 609 AND `PhaseId` = 171 AND `id` = 28610 AND `guid` = 130027;

-- Use the redundant gate commander 129650 for patrol 12965200. Each patrol
-- has either a mounted commander or a preacher, never both together.
UPDATE `creature` SET `position_x` = 1739.78, `position_y` = -5775.24, `position_z` = 116.06, `orientation` = 3.4451, `wander_distance` = 0, `MovementType` = 2
WHERE `map` = 609 AND `PhaseId` = 171 AND `guid` IN (129646, 129677) AND `id` IN (28936, 28939);
UPDATE `creature` SET `position_x` = 1605.68, `position_y` = -5769.41, `position_z` = 116.09, `orientation` = 2.6490, `wander_distance` = 0, `MovementType` = 2
WHERE `map` = 609 AND `PhaseId` = 171 AND `guid` IN (129648, 129672) AND `id` IN (28936, 28939);
UPDATE `creature` SET `position_x` = 1747.20, `position_y` = -5958.90, `position_z` = 116.26, `orientation` = 0.9770, `wander_distance` = 0, `MovementType` = 2
WHERE `map` = 609 AND `PhaseId` = 171 AND `guid` IN (129650, 129680) AND `id` IN (28936, 28939);

DELETE FROM `creature_addon` WHERE `guid` IN (129646, 129677, 129648, 129672, 129650, 129680);
INSERT INTO `creature_addon` (`guid`, `waypointPathId`, `mount`) VALUES
(129646, 12964600, 2404), (129677, 12964600, 0),
(129648, 12964800, 2404), (129672, 12964800, 0),
(129650, 12965200, 2404), (129680, 12965200, 0);

DELETE FROM `pool_members` WHERE `type` = 0 AND `poolSpawnId` IN (22349, 22351, 22356) AND `spawnId` IN (129646, 129677, 129648, 129672, 129650, 129680);
DELETE FROM `pool_template` WHERE `entry` IN (22349, 22351, 22356);
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(22349, 1, 'New Avalon - Scarlet patrol 12964600'),
(22351, 1, 'New Avalon - Scarlet patrol 12964800'),
(22356, 1, 'New Avalon - Scarlet patrol 12965200');
INSERT INTO `pool_members` (`type`, `spawnId`, `poolSpawnId`, `chance`, `description`) VALUES
(0, 129646, 22349, 0, 'Scarlet Commander'), (0, 129677, 22349, 0, 'Scarlet Preacher'),
(0, 129648, 22351, 0, 'Scarlet Commander'), (0, 129672, 22351, 0, 'Scarlet Preacher'),
(0, 129650, 22356, 0, 'Scarlet Commander'), (0, 129680, 22356, 0, 'Scarlet Preacher');

DELETE FROM `waypoint_data` WHERE `id` IN (12964600, 12964800, 12965200);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `move_type`) VALUES
(12964600, 1, 1732.11, -5776.87, 115.589, 0),
(12964600, 2, 1728.72, -5777.74, 115.262, 0),
(12964600, 3, 1718.53, -5780.24, 114.403, 0),
(12964600, 4, 1713.24, -5780.54, 114.028, 0),
(12964600, 5, 1698.87, -5780.64, 113.636, 0),
(12964600, 6, 1699.34, -5786.9, 114.22, 0),
(12964600, 7, 1699.64, -5796.75, 115.044, 0),
(12964600, 8, 1699.73, -5805.7, 115.703, 0),
(12964600, 9, 1699.69, -5809.83, 115.933, 0),
(12964600, 10, 1699.73, -5805.7, 115.703, 0),
(12964600, 11, 1699.64, -5796.75, 115.044, 0),
(12964600, 12, 1699.34, -5786.9, 114.22, 0),
(12964600, 13, 1698.87, -5780.64, 113.636, 0),
(12964600, 14, 1713.24, -5780.54, 114.028, 0),
(12964600, 15, 1718.53, -5780.24, 114.403, 0),
(12964600, 16, 1728.72, -5777.74, 115.262, 0),
(12964600, 17, 1732.11, -5776.87, 115.589, 0),
(12964600, 18, 1739.78, -5775.24, 116.06, 0),
(12964800, 1, 1624.65, -5775.75, 116.118, 0),
(12964800, 2, 1633.19, -5776.35, 116.135, 0),
(12964800, 3, 1643.35, -5777.64, 116.173, 0),
(12964800, 4, 1650.32, -5778.36, 116.156, 0),
(12964800, 5, 1660.28, -5779.68, 116.114, 0),
(12964800, 6, 1660.86, -5783.13, 116.116, 0),
(12964800, 7, 1662.02, -5792.15, 116.12, 0),
(12964800, 8, 1662.83, -5799.71, 116.12, 0),
(12964800, 9, 1662.02, -5792.15, 116.12, 0),
(12964800, 10, 1660.86, -5783.13, 116.116, 0),
(12964800, 11, 1660.28, -5779.68, 116.114, 0),
(12964800, 12, 1650.32, -5778.36, 116.156, 0),
(12964800, 13, 1643.35, -5777.64, 116.173, 0),
(12964800, 14, 1633.19, -5776.35, 116.135, 0),
(12964800, 15, 1624.65, -5775.75, 116.118, 0),
(12964800, 16, 1605.68, -5769.41, 116.09, 0),
(12965200, 1, 1750.42, -5952.79, 116.165, 0),
(12965200, 2, 1752.08, -5949.71, 116.137, 0),
(12965200, 3, 1757.09, -5940.48, 116.12, 0),
(12965200, 4, 1760.35, -5934.29, 116.119, 0),
(12965200, 5, 1766.73, -5921.46, 116.12, 0),
(12965200, 6, 1772.87, -5923.81, 116.113, 0),
(12965200, 7, 1779.4, -5926.32, 116.119, 0),
(12965200, 8, 1785.94, -5928.83, 116.123, 0),
(12965200, 9, 1797.67, -5933.39, 115.997, 0),
(12965200, 10, 1785.94, -5928.83, 116.123, 0),
(12965200, 11, 1779.4, -5926.32, 116.119, 0),
(12965200, 12, 1772.87, -5923.81, 116.113, 0),
(12965200, 13, 1766.73, -5921.46, 116.12, 0),
(12965200, 14, 1760.35, -5934.29, 116.119, 0),
(12965200, 15, 1757.09, -5940.48, 116.12, 0),
(12965200, 16, 1752.08, -5949.71, 116.137, 0),
(12965200, 17, 1750.42, -5952.79, 116.165, 0),
(12965200, 18, 1747.2, -5958.9, 116.26, 0);
