-- The Sun Gate. Restore the lower beam endpoint and assign each controller
-- its own target (AzerothCore spawns 63582-63585, build 15595 spells).
DELETE FROM creature WHERE guid=96886 AND id=17889;
INSERT INTO creature (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,curhealth) VALUES
(96886,17889,530,3525,3525,169,-2143.43,-10692,64.7658,4.93928,300,42);
UPDATE gameobject_template SET ScriptName='go_bloodmyst_sun_gate' WHERE entry=182026;
UPDATE gameobject_template_addon SET flags=flags|16 WHERE entry=182026;
UPDATE creature_template SET AIName='SmartAI' WHERE entry=17886;
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry IN (31411,31412,31413,31414,38096);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,ConditionValue3,Comment) VALUES
(13,1,31411,31,3,17889,63610,'Stabilize Sun Gate I - Beam endpoint'),
(13,1,31412,31,3,17889,96886,'Stabilize Sun Gate II - Beam endpoint'),
(13,1,31413,31,3,17889,63611,'Stabilize Sun Gate III - Beam endpoint'),
(13,1,31414,31,3,17889,63609,'Stabilize Sun Gate IV - Beam endpoint'),
(13,1,38096,31,3,17886,0,'Destroy the nearest Sunhawk Portal Controller');
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid IN (-63582,-63583,-63584,-63585);
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,action_type,action_param1,action_param2,target_type,comment) VALUES
(-63582,0,0,11,100,0,11,31414,2,1,'Sunhawk Portal Controller - On spawn - Stabilize Sun Gate'),
(-63582,0,1,8,100,38096,41,1,300,1,'Sunhawk Portal Controller - On destruction - Remove beam for five minutes'),
(-63583,0,0,11,100,0,11,31411,2,1,'Sunhawk Portal Controller - On spawn - Stabilize Sun Gate'),
(-63583,0,1,8,100,38096,41,1,300,1,'Sunhawk Portal Controller - On destruction - Remove beam for five minutes'),
(-63584,0,0,11,100,0,11,31412,2,1,'Sunhawk Portal Controller - On spawn - Stabilize Sun Gate'),
(-63584,0,1,8,100,38096,41,1,300,1,'Sunhawk Portal Controller - On destruction - Remove beam for five minutes'),
(-63585,0,0,11,100,0,11,31413,2,1,'Sunhawk Portal Controller - On spawn - Stabilize Sun Gate'),
(-63585,0,1,8,100,38096,41,1,300,1,'Sunhawk Portal Controller - On destruction - Remove beam for five minutes');
