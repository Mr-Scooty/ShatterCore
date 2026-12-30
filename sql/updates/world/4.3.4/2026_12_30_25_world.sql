-- Leader of the Pack already casts 69027 on reward. Keep the Allen
-- conversation without forcing the earthquake a second time on the giver.
DELETE FROM smart_scripts WHERE entryorguid=36290 AND source_type=0 AND id=0 AND action_type=11 AND action_param1=69027;
UPDATE smart_scripts SET event_type=20,event_param1=14386,comment='Leader of the Pack - On reward - Speak to Melinda'
WHERE entryorguid=36290 AND source_type=0 AND id=1 AND action_type=1;

-- The three personal Tal'doren actors are summoned by spell 72777.
UPDATE creature_template SET ScriptName='npc_gilneas_taldoren_reunion' WHERE entry IN (38766,38767,38768);

-- Both deck ropes use the same goober template. Each rider gets a carrier.
UPDATE gameobject_template SET ScriptName='go_gilneas_gunship_rope' WHERE entry=204428;
UPDATE creature_template SET ScriptName='npc_gilneas_gunship_rope' WHERE entry=43793;
