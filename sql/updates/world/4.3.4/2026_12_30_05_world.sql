-- Grim Batol (normal) - archers only target players fighting Throngus.
DELETE FROM `spell_script_names` WHERE `spell_id` = 74944 AND `ScriptName` = 'spell_throngus_flaming_arrow';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(74944, 'spell_throngus_flaming_arrow');
