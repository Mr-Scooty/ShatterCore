-- The existing Erunak vehicle already carries Ghur'sha in seat zero.
-- Only the normal difficulty uses these creature AIs and spell IDs.
UPDATE creature_template SET ScriptName='npc_tott_erunak_stonespeaker' WHERE entry=40825 AND ScriptName='';
UPDATE creature_template SET ScriptName='boss_mindbender_gursha' WHERE entry=40788 AND ScriptName='';

DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((76207,'spell_tott_enslave'),(76307,'spell_tott_absorb_magic'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(76207,'spell_tott_enslave'),
(76307,'spell_tott_absorb_magic');
