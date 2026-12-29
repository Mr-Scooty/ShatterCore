-- The Eye of the Storm. Only the local quest holder can start the vision.
-- The spellcaster object is target 0 and the player is target 1.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=94687 AND `SourceGroup`=0 AND `ElseGroup` IN (0,1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(17,94687,0,31,0,5,207416,0,'Waters of Farseeing - Stormwind basin'),
(17,94687,0,9,1,28826,0,0,'Waters of Farseeing - Require The Eye of the Storm (Alliance)'),
(17,94687,0,1,1,94687,0,1,'Waters of Farseeing - Already viewing (Alliance)'),
(17,94687,1,31,0,5,207414,0,'Waters of Farseeing - Orgrimmar basin'),
(17,94687,1,9,1,28805,0,0,'Waters of Farseeing - Require The Eye of the Storm (Horde)'),
(17,94687,1,1,1,94687,0,1,'Waters of Farseeing - Already viewing (Horde)');

DELETE FROM `spell_linked_spell` WHERE `spell_trigger`=94687 AND `spell_effect`=94688 AND `type`=1;
INSERT INTO `spell_linked_spell` (`spell_trigger`,`spell_effect`,`type`,`comment`) VALUES
(94687,94688,1,'Waters of Farseeing - Start the two-second timer on hit');

DELETE FROM `spell_script_names` WHERE `spell_id`=94688 AND `ScriptName`='spell_waters_of_farseeing_timer';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (94688,'spell_waters_of_farseeing_timer');
