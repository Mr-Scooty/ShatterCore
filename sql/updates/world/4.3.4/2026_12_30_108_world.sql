-- Ranger Sareyn's patrol at the northern edge of the Dead Scar.
-- Use a summon group rather than reserving three permanent creature GUIDs.
UPDATE creature_template SET AIName='SmartAI' WHERE entry IN (15942,15655);
DELETE FROM creature_text WHERE CreatureID=15942 AND GroupID=0 AND ID IN (0,1,2);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,comment)
SELECT 15942,0,ID-12417,Text1,14,100,ID,'Ranger Sareyn - Dead Scar defense'
FROM broadcast_text WHERE ID IN (12417,12418,12419);

DELETE FROM creature_summon_groups WHERE summonerId=15942 AND summonerType=0 AND groupId=1;
INSERT INTO creature_summon_groups (summonerId,summonerType,groupId,entry,position_x,position_y,position_z,orientation,summonType,summonTime) VALUES
(15942,0,1,15655,8607.49,-6788.45,101.939,0.008367,1,120000),
(15942,0,1,15654,8605.56,-6790.09,102.006,0.008367,1,120000),
(15942,0,1,15654,8605.38,-6786.45,102.584,0.008367,1,120000);

-- Leave ordinary Plaguebone Pillagers and Rotlimb Cannibals on their patrols.
-- Only Sareyn's summons receive this order. The lead attacker signals arrival.
DELETE FROM smart_scripts WHERE source_type=0 AND ((entryorguid=15942 AND id IN (0,1,2))
 OR (entryorguid=15655 AND id IN (0,1,2,3)) OR (entryorguid=15654 AND id IN (1,2,3)));
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,target_x,target_y,target_z,comment) VALUES
(15942,0,0,0,1,100,10000,30000,300000,540000,107,1,0,1,0,0,0,'Ranger Sareyn - Out of combat - Spawn Dead Scar attackers'),
(15942,0,1,0,17,100,0,0,0,0,45,1,1,7,0,0,0,'Ranger Sareyn - On summon - Start the charge'),
(15942,0,2,0,38,100,1,2,0,0,1,0,0,1,0,0,0,'Ranger Sareyn - On arrival - Rally the rangers'),
(15655,0,0,1,38,100,1,1,0,0,59,1,0,1,0,0,0,'Rotlimb Cannibal - On order - Run'),
(15655,0,1,0,61,100,0,0,0,0,69,1,0,8,8648.83,-6790.43,96.2708,'Rotlimb Cannibal - On order - Lead the charge'),
(15655,0,2,3,34,100,8,1,0,0,45,1,2,23,0,0,0,'Rotlimb Cannibal - On arrival - Alert Ranger Sareyn'),
(15654,0,1,2,38,100,1,1,0,0,59,1,0,1,0,0,0,'Plaguebone Pillager - On order - Run'),
(15654,0,2,0,61,100,0,0,0,0,69,1,0,8,8648.83,-6790.43,96.2708,'Plaguebone Pillager - On order - Charge the rangers');

-- The rally point is outside normal melee aggro range.
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,action_type,target_type,target_param1,target_param2,comment) VALUES
(15655,0,3,61,100,0,0,49,19,15938,35,'Rotlimb Cannibal - On arrival - Attack the nearest ranger'),
(15654,0,3,34,100,8,1,49,19,15938,35,'Plaguebone Pillager - On arrival - Attack the nearest ranger');
