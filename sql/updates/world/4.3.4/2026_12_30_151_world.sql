-- Foe Reaper has no scripted death phase. The offline aura and immunity gate the intro.
UPDATE `creature_template` SET `StaticFlags` = `StaticFlags` & ~0x8 WHERE `entry` = 48941;

-- Vehicle spell clicks use the difficulty entry. Only burning machines can be piloted.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (48803, 48804) AND `SourceEntry` = 46598
    AND `ConditionTypeOrReference` = 1 AND `ConditionValue1` = 91737;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `Comment`) VALUES
(18, 48803, 46598, 1, 1, 91737, 'Defias Watcher (Heroic) - Requires On Fire!'),
(18, 48804, 46598, 1, 1, 91737, 'Defias Reaper (Heroic) - Requires On Fire!');
UPDATE `creature_template` SET `spell1` = 91734, `spell2` = 91735, `spell3` = 91736, `spell4` = 0 WHERE `entry` IN (48803, 48804);
UPDATE `creature_template` SET `ScriptName` = 'npc_foe_reaper_5000_prototype' WHERE `entry` = 49208;

-- Each instance tracks its own Prototype Prodigy attempt.
DELETE FROM `world_state` WHERE `ID` = 5718;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(5718, 0, '36', 'Deadmines - Foe Reaper 5000 - Prototype Prodigy');
