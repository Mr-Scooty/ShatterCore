-- Runeforging credit. Bind only the ten weapon engravings from skill 776 in build 15595.
DELETE FROM spell_script_names WHERE ScriptName='spell_q12842_runeforging';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(53323,'spell_q12842_runeforging'),
(53331,'spell_q12842_runeforging'),
(53341,'spell_q12842_runeforging'),
(53342,'spell_q12842_runeforging'),
(53343,'spell_q12842_runeforging'),
(53344,'spell_q12842_runeforging'),
(54446,'spell_q12842_runeforging'),
(54447,'spell_q12842_runeforging'),
(62158,'spell_q12842_runeforging'),
(70164,'spell_q12842_runeforging');
