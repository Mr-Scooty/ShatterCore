-- War Dance. Orno is the quest target at Stonetalon Pass. Only the
-- encounter version of Baine (not his Thunder Bluff spawn) joins the fight.
DELETE FROM creature WHERE guid=9106040 AND id=36931;
INSERT INTO creature (guid,id,map,zoneId,areaId,PhaseId,equipment_id,position_x,position_y,position_z,orientation,spawntimesecs,wander_distance,MovementType) VALUES
(9106040,36931,1,215,4836,169,1,-601,190,53.07,4.9,30,0,0);

UPDATE creature_template SET ScriptName='npc_mulgore_orno_grimtotem' WHERE entry=36931;
-- The scene controls when Baine charges. Aggro from the ambushers is too early.
DELETE FROM smart_scripts WHERE entryorguid=37058 AND source_type=0 AND id=0 AND action_type=11 AND action_param1=69879;
UPDATE creature_template SET AIName='' WHERE entry=37058 AND AIName='SmartAI';

-- Baine's second stomp follows Charge and only knocks back Orno.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=69847;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,1,69847,31,3,36931,'War Stomp - Only Orno Grimtotem');

-- Use the client broadcast references for localized lines and Baine's voice.
DELETE FROM creature_text WHERE (CreatureID=36931 AND GroupID BETWEEN 0 AND 3) OR (CreatureID=37058 AND GroupID BETWEEN 0 AND 5);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextId,comment)
SELECT 36931,FIELD(ID,36893,36896,36899,36917)-1,0,Text,12,LanguageID,100,ID,'Orno Grimtotem - War Dance'
FROM broadcast_text WHERE ID IN (36893,36896,36899,36917);
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextId,comment)
SELECT 37058,FIELD(ID,36894,36900,36901,36916,42893,42894)-1,0,Text,12,LanguageID,100,ID,'Baine Bloodhoof - War Dance'
FROM broadcast_text WHERE ID IN (36894,36900,36901,36916,42893,42894);
