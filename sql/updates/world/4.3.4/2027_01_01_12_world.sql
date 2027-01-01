-- Baradin Hold - keep Alizabal as the source of Seething Hate's split damage.
DELETE FROM `spell_script_names` WHERE `spell_id` = 105067 AND `ScriptName` = 'spell_alizabal_seething_hate_periodic';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (105067,'spell_alizabal_seething_hate_periodic');
