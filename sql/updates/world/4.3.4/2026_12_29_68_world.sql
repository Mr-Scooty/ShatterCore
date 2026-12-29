-- Call of Duty. The transport now assembles the expedition at the pier.
-- Each NPC walks aboard and remains a passenger with the same GUID.
DELETE FROM creature WHERE map=0 AND areaId=4411 AND guid BETWEEN 9001044 AND 9001056
  AND id IN (42021,42022,42059,42094,42095,42096,42103);
UPDATE creature_template SET ScriptName='' WHERE entry=42103 AND ScriptName='npc_vashjir_captain_taylor';

-- The phased dock trigger summons each contingent before it becomes
-- visible to players. Reuse the vacated Captain Taylor spawn ID.
DELETE FROM creature WHERE guid=9001056 AND id=12999 AND map=0 AND areaId=4411;
INSERT INTO creature (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,orientation,ScriptName)
VALUES (9001056,12999,0,1519,4411,170,-8294.0,1407.0,4.46,1.57,'');

-- Mack's reply was playing Adarrah's shout. Use the matching broadcast
-- records for both of his comments about Budd.
UPDATE creature_text SET Sound=21277, BroadcastTextId=42089 WHERE CreatureID=39478 AND GroupID=4 AND ID=0;
DELETE FROM creature_text WHERE CreatureID=39478 AND GroupID=6 AND ID=0;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Sound,BroadcastTextId,Comment)
SELECT 39478,6,0,Text,12,LanguageID,100,EmoteID1,SoundEntriesID,ID,'Mack Fearsen - Budd at sea'
FROM broadcast_text WHERE ID=39680;
