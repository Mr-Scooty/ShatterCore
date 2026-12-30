-- Grandma's Cat. Chance was duplicated and Lucius was permanently immune.
DELETE FROM creature_addon WHERE guid IN (255956,255958);
DELETE FROM creature WHERE map=654 AND ((guid=255956 AND id=36461) OR (guid=255958 AND id=36459));
UPDATE creature_template SET npcflag=npcflag|16777216, ScriptName='npc_gilneas_chance' WHERE entry=36459;
UPDATE creature_template SET ScriptName='npc_gilneas_lucius_the_cruel' WHERE entry=36461;
UPDATE creature_loot_template SET QuestRequired=1 WHERE Entry=36461 AND Item=49281;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36459 AND SourceEntry=68743;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment) VALUES
(18,36459,68743,9,14401,'Chance - interact while on Grandma''s Cat');

-- The Hungry Ettin. The ridden horse handles delivery to Lorna.
UPDATE creature_template SET npcflag=npcflag|16777216 WHERE entry=36540;
UPDATE creature_template SET ScriptName='' WHERE entry=36555 AND ScriptName='npc_mountain_horse_follower';
DELETE FROM creature WHERE guid=8001000 AND id=800100 AND map=654;
DELETE FROM creature_template WHERE entry=800100 AND ScriptName='npc_lorna_horse_trigger';
