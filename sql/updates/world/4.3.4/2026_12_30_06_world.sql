-- Grim Batol - two hatchlings per egg on normal difficulty.
DELETE FROM `spell_script_names` WHERE `spell_id` = 91058 AND `ScriptName` = 'spell_erudax_summon_twilight_hatchling';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(91058, 'spell_erudax_summon_twilight_hatchling');
