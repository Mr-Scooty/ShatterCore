-- A Daughter's Embrace. Keep Lilian with the player between Sanders and the tower.
DELETE FROM spell_area WHERE spell=73306 AND quest_start=25046;
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,gender,flags,quest_start_status,quest_end_status)
VALUES (73306,85,25046,0,0,0,2,3,8,0);
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=13158 AND id=0 AND action_param1=73306;
UPDATE creature_template SET AIName='' WHERE entry=13158 AND AIName='SmartAI';

-- These three actors must survive until Lilian arrives. Reuse her timed
-- dialogue, shadow hops and attacks. Credit is tied to her father's death.
UPDATE creature_template SET AIName='',unit_flags=unit_flags | 768 WHERE entry IN (1660,1665,39097);
UPDATE creature_template SET ScriptName='npc_tirisfal_high_priest_voss' WHERE entry=39097;
UPDATE creature SET spawntimesecs=IF(id=39097,20,50) WHERE guid IN (327479,327480,327481) AND id IN (1660,1665,39097);
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid IN (1660,1665,39097) AND event_type=75)
 OR (source_type=9 AND entryorguid IN (166000,166500,3909700))
 OR (source_type=9 AND entryorguid=3903801 AND id=20 AND action_type=33);
UPDATE smart_scripts SET event_type=38,event_param1=1,event_param2=1,event_param3=0,event_param4=0,
 action_param3=1,comment='Lilian Voss - On data set by High Priest Voss - Begin confrontation'
WHERE entryorguid=39038 AND source_type=0 AND id=4;
UPDATE smart_scripts SET event_flags=event_flags | 512
WHERE (entryorguid=39038 AND source_type=0) OR (entryorguid IN (3903800,3903801) AND source_type=9);
