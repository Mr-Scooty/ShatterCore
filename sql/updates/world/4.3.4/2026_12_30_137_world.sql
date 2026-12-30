-- Keep the heroic Seedling Pod on the same 14-yard ring as the normal one.
DELETE FROM spell_script_names WHERE spell_id=94991 AND ScriptName='spell_ammunae_summon_seedling_pod';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (94991,'spell_ammunae_summon_seedling_pod');
