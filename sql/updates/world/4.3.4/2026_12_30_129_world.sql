-- Mindbender Ghur'sha uses distinct spells in heroic mode.
DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((91413,'spell_tott_enslave'),(91492,'spell_tott_absorb_magic'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(91413,'spell_tott_enslave'),
(91492,'spell_tott_absorb_magic');
