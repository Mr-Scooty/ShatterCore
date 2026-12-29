-- The gauntlet and both Waterspout waves already summon these creatures at the windows.
-- Preserve the existing heroic spawns.
UPDATE creature SET spawnMask=2 WHERE map=643 AND spawnMask=3 AND
    ((id=41139 AND guid IN (255013,255015)) OR (id=44404 AND guid IN (255058,255059,255062,255063)));

UPDATE creature_template SET ScriptName='npc_tott_faceless_watcher' WHERE entry=40936 AND ScriptName='' AND AIName='';
DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((76790,'spell_tott_bubble_shield'),(76609,'spell_tott_void_rip'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(76790,'spell_tott_bubble_shield'),
(76609,'spell_tott_void_rip');

-- Normal dungeon events only (event_flags=2). Keep the existing entrance invaders' other actions.
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (40584,41139,40634,40935,40943) AND AIName='' AND ScriptName='';
DELETE FROM smart_scripts WHERE source_type=0 AND event_flags=2 AND
    ((entryorguid=39616 AND id=2) OR (entryorguid IN (40584,40634,40935,40943) AND id IN (0,1)) OR (entryorguid=41139 AND id IN (0,1,2)));
INSERT INTO smart_scripts
(entryorguid,source_type,id,event_type,event_flags,event_param1,event_param2,event_param3,event_param4,event_param5,
 action_type,action_param1,action_param2,target_type,target_param1,target_param2,comment) VALUES
(39616,0,2,0,2,7000,10000,18000,22000,0,11,76790,0,1,0,0,'Naz''jar Invader - In combat - Bubble Shield'),
(40584,0,0,0,2,2000,4000,5000,7000,0,11,76807,0,2,0,0,'Naz''jar Invader - In combat - Lacerate'),
(40584,0,1,0,2,7000,10000,18000,22000,0,11,76790,0,1,0,0,'Naz''jar Invader - In combat - Bubble Shield'),
(41139,0,0,0,2,1000,1500,2400,2800,0,11,76815,64,2,0,0,'Naz''jar Spiritmender - In combat - Wrath'),
(41139,0,1,0,2,8000,11000,14000,17000,0,11,76820,0,5,40,1,'Naz''jar Spiritmender - In combat - Hex'),
(41139,0,2,74,2,0,65,40,5000,7000,11,76813,0,7,0,0,'Naz''jar Spiritmender - Friendly health below 65% - Healing Wave'),
(40634,0,0,0,2,1000,2000,2500,3000,0,11,75813,64,2,0,0,'Naz''jar Tempest Witch - In combat - Chain Lightning'),
(40634,0,1,0,2,9000,12000,14000,16000,0,11,75992,0,5,40,1,'Naz''jar Tempest Witch - In combat - Lightning Surge'),
(40935,0,0,0,2,0,500,15000,19000,0,11,76516,0,2,0,0,'Gilgoblin Hunter - In combat - Poisoned Spear'),
(40935,0,1,67,2,4000,6000,0,0,0,11,76520,0,2,0,0,'Gilgoblin Hunter - Behind victim - Backstab'),
(40943,0,0,0,2,1000,1500,2400,2800,0,11,76535,64,2,0,0,'Gilgoblin Aquamage - In combat - Water Bolt'),
(40943,0,1,0,2,6000,9000,12000,16000,0,11,76560,0,1,0,0,'Gilgoblin Aquamage - In combat - Tsunami');
