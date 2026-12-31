-- Grandma's Cat (14401). Keep the questgiver at Wahl Cottage (255866).
-- The second position is the starting point for her scripted intervention.
DELETE ca, c FROM `creature` c
LEFT JOIN `creature_addon` ca ON ca.`guid` = c.`guid`
WHERE c.`guid` = 255957 AND c.`id` = 36458 AND c.`map` = 654;

-- Suppress the pickup cursor for the player whose Lucius already has Chance.
UPDATE `conditions` SET `ScriptName` = 'condition_gilneas_chance'
WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 36459 AND `SourceEntry` = 68743
    AND `ConditionTypeOrReference` = 9 AND `ConditionValue1` = 14401;
