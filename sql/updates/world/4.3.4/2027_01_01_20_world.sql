-- Bastion of Twilight. Carry the same raid-size rotations into heroic trash packs and their summons.
-- Preserve the one-shot flag and each Empower Elemental check.
UPDATE `smart_scripts`
SET `event_flags`=`event_flags` | ((`event_flags` & 6) << 2),
    `comment`=REPLACE(`comment`,' (Normal)','')
WHERE `source_type`=0 AND (`event_flags` & 30) IN (2,4,6)
    AND `entryorguid` IN (45265,45267,45676,45687,45699,45700,45703,45721,45858,45885,46951,46952,
        47081,47086,47087,47150,47151,47152,47161,47180,47302);

-- The 25-player Violent Gale Storm trigger needs the same single-target selection.
DELETE FROM `spell_script_names` WHERE `spell_id`=93356 AND `ScriptName`='spell_bot_random_raid_target';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (93356,'spell_bot_random_raid_target');
