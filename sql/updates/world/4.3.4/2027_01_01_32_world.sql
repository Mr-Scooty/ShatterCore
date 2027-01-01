-- Both heroic Gushing Wound variants must stop ticking below 50% health.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (100719,100720) AND `ScriptName` = 'spell_alysrazor_gushing_wound';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(100719,'spell_alysrazor_gushing_wound'),
(100720,'spell_alysrazor_gushing_wound');
