-- A tagged scout should leave the area unharmed. Prevent further attacks
-- and duplicate tagging while the visible tag is still on it.
UPDATE smart_scripts SET link=1,event_flags=event_flags|1 WHERE source_type=0 AND entryorguid=17326 AND id=0;
DELETE FROM smart_scripts WHERE source_type=0 AND ((entryorguid=17326 AND id IN (1,2,3)) OR (entryorguid=17713 AND id=1));
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment) VALUES
(17326,0,1,2,61,100,0,0,0,0,18,770,1,'Blacksilt Scout - On tagging - Protect the tagged scout'),
(17326,0,2,0,61,100,0,0,0,0,41,7000,1,'Blacksilt Scout - On tagging - Despawn after seven seconds'),
(17326,0,3,0,11,100,0,0,0,0,19,770,1,'Blacksilt Scout - On respawn - Remove protection'),
(17713,0,1,0,0,100,2500,2500,6700,6700,11,20792,2,'Bloodcursed Naga - In combat - Frostbolt');

-- Exarch Admetius was limited to one celebration per grid load. Allow the
-- next party to trigger the ceremony after its five-minute summons expire.
UPDATE smart_scripts SET link=2 WHERE source_type=0 AND entryorguid=17658 AND id=1;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17658 AND id IN (2,3);
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,action_type,action_param1,action_param2,action_param3,target_type,comment) VALUES
(17658,0,2,61,100,0,67,1,300000,300000,1,'Exarch Admetius - After starting the celebration - Schedule reset'),
(17658,0,3,59,100,1,78,0,0,0,1,'Exarch Admetius - After celebration - Allow another ceremony');
