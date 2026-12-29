-- Summon Seedling Pod, normal Halls of Origination.
DELETE FROM `spell_script_names` WHERE `spell_id` = 75621 AND `ScriptName` = 'spell_ammunae_summon_seedling_pod';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(75621,'spell_ammunae_summon_seedling_pod');

-- Sun Strike's lingering damage applies to Rajh's victim only.
DELETE FROM `spell_script_names` WHERE `spell_id` = 73874 AND `ScriptName` = 'spell_rajh_sun_strike_burn';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(73874,'spell_rajh_sun_strike_burn');
