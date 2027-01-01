-- Like the normal versions, heroic Torment procs Vital Spark on direct heals.
UPDATE `spell_proc` SET `ProcFlags` = 0x8800, `SpellPhaseMask` = 0
WHERE `SpellId` IN (100231,100232) AND `ProcFlags` = 0x88800 AND `SpellTypeMask` = 2;

-- The area searches for both heroic Cinderweb spells select one ground target.
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_bethtilac_ground_target' AND `spell_id` IN (97202,99526);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(97202,'spell_bethtilac_ground_target'),
(99526,'spell_bethtilac_ground_target');

-- Fuse now targets the explicit boss. The old nearby-entry filters only
-- apply to a spell with an implicit area search.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 99875 AND `SourceGroup` IN (1,4)
    AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 3 AND `ConditionValue2` IN (52558,54192,54199);
