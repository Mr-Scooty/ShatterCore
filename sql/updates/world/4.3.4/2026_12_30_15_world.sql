-- Share normal Charged Shot damage among the targets within five yards.
DELETE FROM `spell_script_names` WHERE `spell_id` = 89571 AND `ScriptName` = 'spell_hoo_charged_shot';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(89571,'spell_hoo_charged_shot');
