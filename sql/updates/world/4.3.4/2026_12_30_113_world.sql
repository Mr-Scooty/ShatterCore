-- Deliver the Plans to An'telas. Trigger the ambush on turn-in and have
-- the attackers pursue the courier. Summon times are in milliseconds here.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=16237;
DELETE FROM creature_text WHERE CreatureID=16237 AND GroupID=0 AND ID=0;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,comment)
SELECT 16237,0,0,Text,12,100,ID,'Magister Sylastor - Ambush at An''telas' FROM broadcast_text WHERE ID=12115;

DELETE FROM creature_summon_groups WHERE summonerId=16237 AND summonerType=0 AND groupId=0 AND entry=16238;
INSERT INTO creature_summon_groups (summonerId,summonerType,groupId,entry,position_x,position_y,position_z,orientation,summonType,summonTime) VALUES
(16237,0,0,16238,7448.06,-7268.19,97.59,6.14,4,60000),
(16237,0,0,16238,7451.11,-7279.82,95.58,0.13,4,60000);
DELETE FROM smart_scripts WHERE entryorguid=16237 AND source_type=0 AND id IN (0,1);
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,action_type,action_param1,action_param2,target_type,comment) VALUES
(16237,0,0,1,20,100,9166,1,0,0,7,'Magister Sylastor - On reward of Deliver the Plans - Warn the player'),
(16237,0,1,0,61,100,0,107,0,1,1,'Magister Sylastor - After warning - Summon two Night Elf Ambushers');

-- The friendly health event already selects the injured ally as the invoker.
-- The old zero-yard creature search discarded that selection.
UPDATE smart_scripts SET target_type=7 WHERE source_type=0 AND event_type=74 AND target_type=9
 AND ((entryorguid=16331 AND action_param1=11431) OR (entryorguid=16343 AND action_param1=7154));

-- Ignore only the default power calculation. The spell script checks
-- and charges the sacrifice. Retain the cast time, range and interrupts.
UPDATE smart_scripts SET action_param2=2,action_param3=4
 WHERE entryorguid=16343 AND source_type=0 AND event_type=74 AND action_type=11 AND action_param1=7154;
DELETE FROM spell_script_names WHERE spell_id=7154 AND ScriptName='spell_ghostlands_dark_offering';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (7154,'spell_ghostlands_dark_offering');

-- Wildlife and Shalandis Isle. Use the behavior and timings from AzerothCore.
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (16347,16353);
DELETE FROM smart_scripts WHERE (source_type=0 AND ((entryorguid IN (16347,16353) AND id=0) OR (entryorguid=16331 AND id=2)))
 OR (source_type=9 AND entryorguid=1633100 AND id IN (0,1));
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,comment) VALUES
(16347,0,0,4,100,0,0,0,0,0,11,32918,32,2,'Starving Ghostclaw - On aggro - Chilling Howl'),
(16353,0,0,2,100,1,20,80,0,0,11,8281,32,2,'Mistbat - At 20 to 80 percent health - Sonic Burst'),
(16331,0,2,1,100,0,10000,110000,90000,110000,80,1633100,0,1,'Darnassian Druid - Out of combat - Channel nature magic'),
(1633100,9,0,0,100,0,0,0,0,0,11,28892,0,1,'Darnassian Druid - Start Nature Channeling'),
(1633100,9,1,0,100,0,20000,20000,0,0,92,0,28892,1,'Darnassian Druid - End Nature Channeling');
