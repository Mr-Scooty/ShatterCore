-- The glass protecting the second floor opens on Anraphet's death.
-- Keep the Ptah alternative on heroic only.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 12646 AND `SourceEntry` = 1 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(15,12646,1,0,13,2,3,2,'Lift of the Makers - Second floor after Anraphet'),
(15,12646,1,1,19,2,0,0,'Lift of the Makers - Ptah alternative on heroic'),
(15,12646,1,1,13,1,3,2,'Lift of the Makers - Second floor after Earthrager Ptah on heroic');

-- The normal channel damages the beam location, once per tick.
DELETE FROM `spell_script_names` WHERE `spell_id` = 76912 AND `ScriptName` = 'spell_anraphet_alpha_beams_channel';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(76912,'spell_anraphet_alpha_beams_channel');
