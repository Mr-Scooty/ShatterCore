-- End Time. Achievement criteria 18138 and 18499 check instance world states.
DELETE FROM `world_state` WHERE `ID` IN (6044,6225);
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `AreaIDs`, `ScriptName`, `Comment`) VALUES
(6044, 0, '938', '', '', 'End Time - Moon Guard failed'),
(6225, 0, '938', '', '', 'End Time - Severed Ties eligible');

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_echo_of_baine_throw_totem';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(101603,'spell_echo_of_baine_throw_totem');
