-- Madness 25N. Use the base vehicle entry for the 56173 accessory set.
-- An override with the same kit redirects accessory lookup to the empty 57969 set.
UPDATE `creature_template` SET `VehicleId`=0 WHERE `entry`=57969 AND `VehicleId`=1849;

-- These creatures use actual deaths to advance the fight. Keep the scripted
-- death prevention on Deathwing, Goriona and Corrupted Blood.
UPDATE `creature_template` SET `StaticFlags`=`StaticFlags` & ~8
WHERE `entry` IN (56427,57699, 56231,57437, 56700,57463);
