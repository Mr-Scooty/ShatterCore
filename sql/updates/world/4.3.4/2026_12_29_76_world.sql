-- Submerge ticks once per second. Limit each force cast to a single player.
DELETE FROM spell_script_names WHERE spell_id=82190 AND ScriptName='spell_corborus_summon_rock_borer';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(82190,'spell_corborus_summon_rock_borer');

-- The sentries after Slabhide seek reinforcements when engaged.
UPDATE creature_template SET ScriptName='npc_sc_stonecore_sentry' WHERE entry=42695;

-- SmartAI's first morph parameter is a creature entry. 26693 is the display
-- of Force of Earth (43552), but as a creature entry it selects Skadi.
UPDATE smart_scripts SET action_param1=0, action_param2=26693
WHERE entryorguid=43537 AND source_type=0 AND id=7 AND action_type=3 AND action_param1=26693;
