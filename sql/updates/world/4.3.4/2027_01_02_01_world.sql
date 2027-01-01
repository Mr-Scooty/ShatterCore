-- Spirit Link Totem starts both its protective aura and its periodic spell on summon.
UPDATE `creature_template` SET `spell2` = 98017 WHERE `entry` = 53006 AND `spell2` = 0;

DELETE FROM `spell_script_names` WHERE `spell_id` = 98020 AND `ScriptName` = 'spell_sha_spirit_link';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (98020, 'spell_sha_spirit_link');
