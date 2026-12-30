-- Each channel pulse selects one target and casts its own difficulty's bolt.
DELETE FROM spell_script_names WHERE spell_id=92778 AND ScriptName='spell_vp_lightning_lash';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (92778,'spell_vp_lightning_lash');

-- The poison is a melee proc. Use Vapor Form for defense and heal injured allies.
DELETE FROM smart_scripts WHERE source_type=0 AND event_flags=4 AND action_type=11 AND
    (entryorguid,id,action_param1) IN ((45922,0,88182),(45935,1,87779));
UPDATE smart_scripts SET event_flags=6, comment=REPLACE(comment,' (Normal)','')
WHERE source_type=0 AND event_flags=2 AND action_type=11 AND
    (entryorguid,id,action_param1) IN ((45922,1,88186),(45935,3,87779));

-- As on normal, let the stars die and let the wandering pack engage.
-- The controller itself stays invisible and unkillable.
UPDATE creature_template SET StaticFlags=StaticFlags & ~8 WHERE entry IN (45933,52020);
UPDATE creature_template SET flags_extra=flags_extra & ~8192 WHERE entry=45933;
