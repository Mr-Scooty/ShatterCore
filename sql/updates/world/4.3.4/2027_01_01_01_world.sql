-- The portal casts the spell. Check the player (target 1) for faction and level.
-- In 4.3.4 SPELL_FAILED_CUSTOM_ERROR is 175. Message 66 requires level 58.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceId` = 0 AND `ElseGroup` = 0
    AND `SourceEntry` IN (65728, 65729) AND ((`ConditionTypeOrReference` = 27 AND `ConditionValue1` = 58 AND `ConditionValue2` = 3)
    OR (`ConditionTypeOrReference` = 6 AND `ConditionTarget` = 1 AND (`SourceEntry`, `ConditionValue1`) IN ((65728, 469), (65729, 67))));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ErrorType`, `ErrorTextId`, `Comment`) VALUES
(17, 65728, 6, 1, 469, 0, 0, 0, 'Portal to Blasted Lands - Alliance players only'),
(17, 65728, 27, 1, 58, 3, 175, 66, 'Portal to Blasted Lands - Alliance - Requires level 58'),
(17, 65729, 6, 1, 67, 0, 0, 0, 'Portal to Blasted Lands - Horde players only'),
(17, 65729, 27, 1, 58, 3, 175, 66, 'Portal to Blasted Lands - Horde - Requires level 58');

-- Remove the overlapping Orgrimmar portal only if its twin is still in place.
DELETE dup FROM `gameobject` dup
JOIN `gameobject` orig ON orig.`guid` = 211298 AND orig.`id` = dup.`id` AND orig.`map` = dup.`map`
    AND orig.`position_x` = dup.`position_x` AND orig.`position_y` = dup.`position_y` AND orig.`position_z` = dup.`position_z`
    AND orig.`spawnMask` = dup.`spawnMask` AND orig.`phaseUseFlags` = dup.`phaseUseFlags` AND orig.`terrainSwapMap` = dup.`terrainSwapMap`
    AND orig.`phaseMask` = dup.`phaseMask` AND orig.`PhaseId` = dup.`PhaseId` AND orig.`PhaseGroup` = dup.`PhaseGroup`
WHERE dup.`guid` = 218904 AND dup.`id` = 195142 AND dup.`map` = 1;
