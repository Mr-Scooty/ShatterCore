-- I'm on a Diet is per player. The second stack invalidates that player's aura.
DELETE FROM `spell_script_names` WHERE `spell_id` = 92066 AND `ScriptName` = 'spell_cookie_nauseated';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (92066, 'spell_cookie_nauseated');
