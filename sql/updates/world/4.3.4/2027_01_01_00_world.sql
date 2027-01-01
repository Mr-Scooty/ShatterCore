-- The pier blocks line of sight from both portal origins to the passenger.
-- Ignore LOS (0x40) only for these two exit spells. Keep the gameobject as
-- caster so mounted and shapeshifted players can still use the portals.
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`) VALUES
(0, 101260, 64, '', '', 'Darkmoon Island - Portal to Elwynn Forest - Ignore line of sight'),
(0, 103582, 64, '', '', 'Darkmoon Island - Portal to Mulgore - Ignore line of sight')
ON DUPLICATE KEY UPDATE `flags` = `flags` | 64;

-- Check the passenger (target 1) against the faction of each portal.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceId` = 0 AND `ElseGroup` = 0
    AND `ConditionTypeOrReference` = 6 AND `ConditionTarget` = 1 AND (`SourceEntry`, `ConditionValue1`) IN ((101260, 469), (103582, 67));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `Comment`) VALUES
(17, 101260, 6, 1, 469, 'Portal to Elwynn Forest - Alliance players only'),
(17, 103582, 6, 1, 67, 'Portal to Mulgore - Horde players only');
