-- The 25-player Dreadflame controller uses a separate periodic aura.
DELETE FROM `spell_script_names` WHERE `spell_id` = 100952 AND `ScriptName` = 'spell_ragnaros_dreadflame_control_aura_spread';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (100952,'spell_ragnaros_dreadflame_control_aura_spread');

DELETE FROM `spell_script_names` WHERE (`spell_id` = 100157 AND `ScriptName` = 'spell_ragnaros_molten_power')
    OR (`spell_id` = 100567 AND `ScriptName` = 'spell_ragnaros_frozen_meteor');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(100157,'spell_ragnaros_molten_power'),
(100567,'spell_ragnaros_frozen_meteor');
