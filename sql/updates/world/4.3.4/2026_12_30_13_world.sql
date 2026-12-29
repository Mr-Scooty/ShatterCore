-- Normal Vortex Pinnacle. Each half-second pulse chooses one enemy for a bolt.
DELETE FROM `spell_script_names` WHERE `spell_id`=87765 AND `ScriptName`='spell_vp_lightning_lash';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (87765,'spell_vp_lightning_lash');

-- Preserve the original heroic events. Lethargic Poison is already applied on
-- melee hits by 88184. The Assassin's defensive cast is Vapor Form (88186).
UPDATE `smart_scripts` SET `event_flags`=4 WHERE `source_type`=0 AND
    ((`entryorguid`=45922 AND `id`=0) OR (`entryorguid`=45935 AND `id`=1));
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND
    ((`entryorguid`=45922 AND `id`=1) OR (`entryorguid`=45935 AND `id`=3));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(45922,0,1,0,100,2,20000,20000,20000,20000,0,11,88186,1,'Empyrean Assassin - In combat - Cast Vapor Form (Normal)'),
(45935,0,3,74,100,2,0,75,40,8000,10000,11,87779,7,'Temple Adept - On friendly health below 75% - Greater Heal (Normal)');
