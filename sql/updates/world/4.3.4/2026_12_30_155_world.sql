-- The pack rotations and the individual cannon crews were restricted to normal mode.
-- SpellDifficulty handles the heroic versions of casts. Keep the one-shot bits.
UPDATE `smart_scripts` SET `event_flags` = `event_flags` | 4, `comment` = REPLACE(`comment`, ' (normal)', '')
WHERE `source_type` = 0 AND `event_flags` IN (2, 3) AND (
    (`entryorguid` IN (48229,48230,48262,48279,48338,48351,48341,48342,48343,48417,48418,48419,48420,48445,48447,48450,48451,48502,48505,48521,48522,
        -375926,-375931,-375948,-375951,-376005,-376007,-376036,-376042,-376082) AND `id` BETWEEN 20 AND 24)
    OR (`entryorguid` IN (48278,48440,48441,48442) AND `id` = 0)
    OR (`entryorguid` = 48284 AND `id` BETWEEN 3 AND 5));

-- The chained monkeys are ordinary NPCs, including after they change sides.
-- Clear the player-control, rename and immunity bits carried by the heroic templates.
UPDATE `creature_template` SET `unit_flags` = `unit_flags` & ~0x80000018 WHERE `entry` IN (48823,48824,48826,48827);

-- Heroic casters. The wizard boosts a nearby Enforcer. Squallshapers also heal injured allies.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND ((`entryorguid` = 48417 AND `id` = 23) OR (`entryorguid` = 48521 AND `id` = 21));
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(48417,23,0,4,11000,15000,18000,22000,0,11,90947,1,19,48502,30,'Defias Blood Wizard - In Combat - Bloodwash (Heroic)'),
(48521,21,74,4,0,70,30,12000,16000,11,90914,1,7,0,0,'Defias Squallshaper - Friendly below 70% health - Riptide (Heroic)');

-- A spawn addon takes precedence over the template addon. Remove the heroic
-- Camouflage id too, as removal actions use the exact spell id.
UPDATE `creature_template_addon` SET `auras` = '90389' WHERE `entry` = 48792 AND COALESCE(`auras`, '') = '';
UPDATE `creature_template_addon` SET `auras` = '90955' WHERE `entry` = 48791 AND COALESCE(`auras`, '') = '';
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 48505 AND `id` = 25;
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(48505,25,4,4,28,90955,1,'Defias Shadowguard - On Aggro - Remove Camouflage (Heroic)');

-- Both effects of Ogrish Motivation target Kobolds. Whirling Blades pulses
-- from a player and should hit nearby players as well as the Defias.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND
    ((`SourceEntry` = 92748 AND `SourceGroup` = 3 AND `ElseGroup` = 0) OR
     (`SourceEntry` = 90963 AND `SourceGroup` = 1 AND `ElseGroup` BETWEEN 3 AND 6));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,3,92748,0,31,0,3,48229,'Ogrish Motivation - Target Kobold Diggers (Heroic)'),
(13,1,90963,3,31,0,3,48502,'Whirling Blades - Defias Enforcer (Heroic)'),
(13,1,90963,4,31,0,3,48505,'Whirling Blades - Defias Shadowguard (Heroic)'),
(13,1,90963,5,31,0,3,48417,'Whirling Blades - Defias Blood Wizard (Heroic)'),
(13,1,90963,6,31,0,4,0,'Whirling Blades - Nearby players (Heroic)');

-- The gunner spells are cast by the crew. Give riders the aimed action that
-- triggers the heroic stun and impact, and allow them to select the cannon.
UPDATE `creature_template` SET `unit_flags` = `unit_flags` & ~0x02000000, `spell1` = 91789, `spell2` = 0, `spell3` = 0 WHERE `entry` = 48913;
