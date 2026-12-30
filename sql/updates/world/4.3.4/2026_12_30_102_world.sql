-- Razormaw. Start the approach immediately on summoning, even when the
-- spawn point lies outside the player's grid activation range. Flight path
-- and combat intervals from AzerothCore, using ShatterCore movement actions.
UPDATE gameobject_template SET ScriptName='go_bloodmyst_quest_summon' WHERE entry IN (181988,181964);
UPDATE event_scripts SET delay=0,x=-1121.53,y=-12600.8,z=134.03,o=2.86 WHERE id=11087 AND command=10 AND datalong=17592;
DELETE FROM waypoints WHERE entry=17592;
INSERT INTO waypoints (entry,pointid,position_x,position_y,position_z,point_comment) VALUES
(17592,1,-1167.07,-12594.7,133.93,'Razormaw'),
(17592,2,-1200.9,-12554.5,129,'Razormaw'),
(17592,3,-1208.03,-12469.6,94.5,'Razormaw');
UPDATE creature_template_movement SET Ground=1,Flight=1 WHERE CreatureId=17592;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17592;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,comment) VALUES
(17592,0,0,0,0,100,6000,6000,7000,9000,11,31279,0,2,'Razormaw - In combat - Swipe'),
(17592,0,1,0,0,100,26000,30000,26000,30000,11,8873,0,1,'Razormaw - In combat - Flame Breath'),
(17592,0,2,0,0,100,12000,12000,12000,12000,11,14100,0,1,'Razormaw - In combat - Terrifying Roar'),
(17592,0,3,4,54,100,0,0,0,0,48,1,0,1,'Razormaw - On summon - Activate'),
(17592,0,4,5,61,100,0,0,0,0,18,768,0,1,'Razormaw - On summon - Immune during descent'),
(17592,0,5,6,61,100,0,0,0,0,8,0,0,1,'Razormaw - On summon - Passive'),
(17592,0,6,7,61,100,0,0,0,0,60,1,0,1,'Razormaw - On summon - Disable gravity'),
(17592,0,7,0,61,100,0,0,0,0,53,1,17592,1,'Razormaw - On summon - Fly to the pyre'),
(17592,0,8,9,40,100,3,17592,0,0,60,0,0,1,'Razormaw - On landing - Enable gravity'),
(17592,0,9,10,61,100,0,0,0,0,101,0,0,1,'Razormaw - On landing - Set home position'),
(17592,0,10,11,61,100,0,0,0,0,19,768,0,1,'Razormaw - On landing - Remove immunity'),
(17592,0,11,0,61,100,0,0,0,0,8,2,0,1,'Razormaw - On landing - Aggressive');
