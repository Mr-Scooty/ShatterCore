-- Death's Breach. Use Gothik's six localized orders when the Scarlet Ghouls arrive.
DELETE FROM creature_text WHERE CreatureID=28658 AND GroupID=0;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,comment)
SELECT 28658,0,ID-28938,Text,12,100,ID,'Gothik the Harvester - The Gift That Keeps On Giving'
FROM broadcast_text WHERE ID BETWEEN 28938 AND 28943;

-- The Battle For The Ebon Hold. The quest version of Patchwerk has its own strike and nearby credit.
DELETE FROM creature_text WHERE CreatureID=31099 AND GroupID IN (0,1);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,comment)
SELECT 31099,IF(ID<31642,0,1),IF(ID<31642,ID-31640,ID-31642),Text,14,100,ID,'Patchwerk - The Battle For The Ebon Hold'
FROM broadcast_text WHERE ID BETWEEN 31640 AND 31644;
UPDATE creature_template SET AIName='SmartAI' WHERE entry=31099;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=31099;
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,comment) VALUES
(31099,0,0,1,100,15000,30000,45000,60000,1,1,0,1,'Patchwerk - Out of combat - Yell'),
(31099,0,1,4,100,0,0,0,0,1,0,0,1,'Patchwerk - On aggro - Yell'),
(31099,0,2,9,100,0,5,5000,7000,11,58412,0,2,'Patchwerk - In melee range - Cast Hateful Strike'),
(31099,0,3,6,100,0,0,0,0,11,58416,2,1,'Patchwerk - On death - Cast Patchwerk Credit');
