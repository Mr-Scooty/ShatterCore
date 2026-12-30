-- A Special Surprise. Place the Cataclysm prisoners at the two chapel objective markers.
UPDATE creature_template SET unit_flags=33536, AIName='', ScriptName='npc_a_special_surprise' WHERE entry IN (49355,49356);
DELETE FROM creature_addon WHERE guid IN (9105100,9105101);
DELETE FROM creature WHERE guid IN (9105100,9105101) AND id IN (49355,49356);
INSERT INTO creature (guid,id,map,zoneId,areaId,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,curhealth) VALUES
(9105100,49355,609,4298,4352,4,171,1331.83,-5760.10,137.74,3.12,15,10),
(9105101,49356,609,4298,4352,4,171,1327.02,-5739.38,137.58,4.71,15,10);
INSERT INTO creature_addon (guid,StandState,VisFlags,SheathState) VALUES (9105100,8,1,1),(9105101,8,1,1);

-- Use the client's localized lines. Harford's extra interjection goes in group 10.
DELETE FROM creature_text WHERE CreatureID IN (49355,49356) AND GroupID BETWEEN 0 AND 10;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,comment)
SELECT IF(ID<49380,49355,49356), CASE WHEN ID=49373 THEN 10 WHEN ID<49373 THEN ID-49368 WHEN ID<49380 THEN ID-49369 ELSE ID-49380 END,
       0,Text,IF(ID IN (49378,49389),16,12),100,ID,'A Special Surprise'
FROM broadcast_text WHERE ID BETWEEN 49368 AND 49378 OR ID BETWEEN 49380 AND 49389;
