-- Flaming Arrow scans the whole map. Limit it to players in Throngus's fight.
DELETE FROM spell_script_names WHERE spell_id=90810 AND ScriptName='spell_throngus_flaming_arrow';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (90810,'spell_throngus_flaming_arrow');
