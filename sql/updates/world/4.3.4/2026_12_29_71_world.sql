-- Blackrock Caverns, normal. The script factories only opt in on normal.
UPDATE creature_template SET ScriptName='npc_brc_twilight_zealot' WHERE entry=39990 AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_brc_incendiary_spark' WHERE entry=40021 AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_brc_quicksilver' WHERE entry=40004 AND ScriptName='';

DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((76502,'spell_brc_heart_seeker_blade'),(76686,'spell_brc_shadow_prison'),(82301,'spell_brc_burning_heat'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(76502,'spell_brc_heart_seeker_blade'),
(76686,'spell_brc_shadow_prison'),
(82301,'spell_brc_burning_heat');

-- Meteor splits its damage between targets in the impact area.
INSERT INTO spell_custom_attr (entry,attributes) VALUES (76717,8)
ON DUPLICATE KEY UPDATE attributes=attributes | 8;

-- Difficulty flag 2 is normal. Keep the forge patrol's existing idle
-- event and the individual warden scripts that guard Obsidius.
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (40019,40023,40084) AND AIName='' AND ScriptName='';
DELETE FROM smart_scripts WHERE source_type=0 AND (
    (entryorguid=39994 AND id BETWEEN 1 AND 5) OR
    (entryorguid=40017 AND id BETWEEN 1 AND 3) OR
    (entryorguid IN (40019,40023) AND id IN (0,1)) OR
    (entryorguid=40084 AND id=0));
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_flags,event_param1,event_param2,event_param3,event_param4,
                           action_type,action_param1,target_type,target_param1,target_param2,target_param3,comment) VALUES
(39994,0,1,0,2,1000,2000,3000,3000,75,82301,9,40004,0,20,'Conflagration - In combat - Heat nearby Quicksilver'),
(39994,0,2,0,2,1000,2000,3000,3000,75,82301,9,40002,0,20,'Conflagration - In combat - Maintain Burning Heat'),
(39994,0,3,1,2,1000,2000,3000,3000,75,82301,9,40002,0,20,'Conflagration - Out of combat - Maintain Burning Heat'),
(39994,0,4,0,2,3000,5000,9000,12000,11,76618,5,30,1,0,'Conflagration - In combat - Immolate'),
(39994,0,5,0,2,6000,9000,8000,10000,11,76617,1,0,0,0,'Conflagration - In combat - Heat Exhaustion'),
(40017,0,1,0,2,2000,4000,10000,13000,11,76680,2,0,0,0,'Twilight Element Warden - In combat - Chain Lightning'),
(40017,0,2,0,2,5000,7000,7000,10000,11,76677,5,20,1,0,'Twilight Element Warden - In combat - Fire Blast'),
(40017,0,3,0,2,9000,12000,14000,17000,11,76682,5,40,1,0,'Twilight Element Warden - In combat - Frostbomb'),
(40019,0,0,0,2,1000,3000,12000,15000,11,76688,2,0,0,0,'Twilight Obsidian Borer - In combat - Bore'),
(40019,0,1,0,2,7000,9000,17000,20000,11,76686,5,40,1,0,'Twilight Obsidian Borer - In combat - Shadow Prison'),
(40023,0,0,0,2,3000,6000,9000,11000,11,76716,2,0,0,0,'Defiled Earth Rager - In combat - Bludgeoning Strike'),
(40023,0,1,0,2,8000,10000,13000,16000,11,76717,5,60,1,0,'Defiled Earth Rager - In combat - Meteor'),
(40084,0,0,0,2,3000,6000,7000,10000,11,76622,2,0,0,0,'Bellows Slave - In combat - Sunder Armor');
