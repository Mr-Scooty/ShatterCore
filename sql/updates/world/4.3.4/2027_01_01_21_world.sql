-- Firelands. Keep the active Shannox controller referenced by the trash scripts.
DELETE FROM `creature` WHERE `guid` = 338783 AND `map` = 720 AND `id` = 53910;

-- The hippogryph and ambient critters are not part of the hostile trash packs.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (52672,54274,54275,54276,54277)
    AND `id` = 90 AND `action_type` = 63 AND `target_param1` = 9000103;
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` IN (52672,54274,54275,54276,54277) AND `AIName` = 'SmartAI'
    AND NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = `creature_template`.`entry`);

-- Restore both build 15595 Cinderslither Snake models. Magma Rupture uses ground missiles.
UPDATE `creature_template` SET `ScriptName` = '', `modelid1` = 35803, `modelid2` = 6303
WHERE `entry` = 54276 AND `ScriptName` = 'npc_spiral_flame';
