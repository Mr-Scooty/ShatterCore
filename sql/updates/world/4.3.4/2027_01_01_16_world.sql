-- Use the heroic Lightning Rod damage window after Al'Akir's five-second warning.
DELETE FROM `spell_script_names` WHERE `spell_id` = 89666 AND `ScriptName` = 'spell_alakir_lightning_rod_periodic';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(89666,'spell_alakir_lightning_rod_periodic');
