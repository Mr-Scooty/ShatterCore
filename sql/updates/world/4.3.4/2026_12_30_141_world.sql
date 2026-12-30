-- Still filter out companions, but strike the whole heroic party.
DELETE FROM spell_script_names WHERE spell_id=90011 AND ScriptName='spell_siamat_gathered_storms';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (90011,'spell_siamat_gathered_storms');
