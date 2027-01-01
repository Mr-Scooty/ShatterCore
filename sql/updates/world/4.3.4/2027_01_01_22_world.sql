-- Difficulty templates created after the model table was split out have no
-- display records. Without these the 25-player adds cannot enter the map.
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`, `VerifiedBuild`)
SELECT t.`difficulty_entry_1`, m.`Idx`, m.`CreatureDisplayID`, m.`Probability`, m.`VerifiedBuild`
FROM `creature_template` t
JOIN `creature_template_model` m ON m.`CreatureID` = t.`entry`
LEFT JOIN `creature_template_model` d ON d.`CreatureID` = t.`difficulty_entry_1` AND d.`Idx` = m.`Idx`
WHERE t.`entry` IN (52524,52447,53520) AND t.`difficulty_entry_1` IN (990001,990004,990013) AND d.`CreatureID` IS NULL;

-- These nearby-entry effects otherwise select the caster. Consume's second
-- effect triggers the instant kill on the creature being eaten.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (99857,99304,99411,99919)
    AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 3 AND `ConditionValue2` IN (52447,52498,52530);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(13,3,99857,31,3,52447,'Beth''tilac - Consume only Cinderweb Spiderlings'),
(13,3,99304,31,3,52447,'Cinderweb Drone - Consume only Cinderweb Spiderlings'),
(13,1,99411,31,3,52498,'Cinderweb Drone - Leech Venom from Beth''tilac'),
(13,1,99919,31,3,52530,'Blazing Talon Clawshaper - Ignition targets Alysrazor');

-- Vital Spark and Vital Flame respond to direct heals. Incoming heal events
-- do not use the caster's spell phase mask.
UPDATE `spell_proc` SET `ProcFlags` = 0x8800, `SpellPhaseMask` = 0
WHERE `SpellId` IN (99252,99256,100230) AND `ProcFlags` = 0x88800 AND `SpellTypeMask` = 2;
