-- Fel Stomp resolves to 91312 in Heroic via SpellDifficulty. The officers and
-- guards in the halls use the same curse and interrupt as Springvale's adds.
UPDATE `smart_scripts` SET `event_flags` = `event_flags` | 4
WHERE `source_type` = 0 AND `id` = 0 AND `action_type` = 11
  AND (`entryorguid`,`action_param1`) IN ((3864,7139),(3873,7054),(3877,7074));

-- Shadow Charger: fear only when the charge actually reaches its destination.
-- MotionMaster reports either EVENT_CHARGE or EVENT_CHARGE_PREPATH.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 3865;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND ((`entryorguid` = 3865 AND `id` IN (0,1,2)) OR (`entryorguid` = 47143 AND `id` = 1));
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`comment`) VALUES
(3865,0,0,0,3000,6000,18000,24000,11,91309,0,28,45,1,1,'Shadow Charger - In Combat - Charge the farthest player in sight'),
(3865,1,34,0,8,1003,0,0,11,29321,2,1,0,0,0,'Shadow Charger - On Charge - Fear'),
(3865,2,34,0,8,1005,0,0,11,29321,2,1,0,0,0,'Shadow Charger - On Charge (precomputed path) - Fear'),
(47143,1,0,4,3000,5000,9000,11000,11,91426,0,2,0,0,0,'Spitebone Skeleton - In Combat - Penetrating Strike (Heroic)');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (7057,91293) AND `ScriptName` = 'spell_sfk_haunting_spirits';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(7057,'spell_sfk_haunting_spirits'),
(91293,'spell_sfk_haunting_spirits');

-- The cursed player casts the wild summon, so engage that player directly.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 4958;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 4958 AND `id` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`action_type`,`target_type`,`comment`) VALUES
(4958,0,54,49,7,'Haunting Spirit - On Summon - Attack the cursed player');

-- Penetrating Strike explicitly bypasses armor despite being Physical.
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES (91426,0x8000)
ON DUPLICATE KEY UPDATE `attributes` = `attributes` | 0x8000;
