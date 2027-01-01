-- Dragon Soul heroic. Enable both heroic spawn masks for the drakes,
-- return portals and the two approaches on the Wyrmrest level.
UPDATE `creature` SET `spawnMask`=`spawnMask` | 12
WHERE `map`=967 AND `guid` BETWEEN 9011800 AND 9011836;

-- These encounters depend on real deaths. Leave the scripted death guards
-- on the Skyfire, Goriona, Deathwing and Corrupted Blood intact.
UPDATE `creature_template` SET `StaticFlags`=`StaticFlags` & ~8
WHERE `entry` IN (57847,57848,57438,57439,58250,58251);

-- Use the base 56173 accessory set for the shared Deathwing vehicle kit.
UPDATE `creature_template` SET `VehicleId`=0 WHERE `entry` IN (58000,58001) AND `VehicleId`=1849;
