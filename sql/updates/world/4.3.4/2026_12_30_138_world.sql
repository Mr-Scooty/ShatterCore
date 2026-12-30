-- Sun Strike hits the group, but its periodic burn targets Rajh's current victim.
DELETE FROM spell_script_names WHERE spell_id=90009 AND ScriptName='spell_rajh_sun_strike_burn';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (90009,'spell_rajh_sun_strike_burn');
