-- Keep Siamat's normal summons on his platform and select players for Cloud Burst.
DELETE FROM `spell_script_names` WHERE (`spell_id` = 84956 AND `ScriptName` = 'spell_siamat_call_of_sky')
   OR (`spell_id` = 83790 AND `ScriptName` = 'spell_siamat_cloud_burst');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(84956,'spell_siamat_call_of_sky'),
(83790,'spell_siamat_cloud_burst');
