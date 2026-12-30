-- The parabolic jump and client falling checks also apply to heroic Quake.
DELETE FROM spell_script_names WHERE spell_id=92631 AND ScriptName='spell_sc_quake';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (92631,'spell_sc_quake');

-- Patrol addons replace the template auras. Restore these in both modes,
-- and let the tunnel borers cast the difficulty-specific bleed.
UPDATE smart_scripts SET event_flags=6, comment=REPLACE(comment,' (Normal)','')
WHERE source_type=0 AND event_flags=2 AND action_type=11 AND
    (entryorguid,id,action_param1) IN ((42692,2,80222),(43662,0,81710),(42845,0,80028));
