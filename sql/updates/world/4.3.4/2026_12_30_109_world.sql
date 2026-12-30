-- Saltheril's Haven. Keep the seated guest in place and let the others
-- converse, drink, dance and launch fireworks between visits to the tables.
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17056 AND id=0;
UPDATE creature_template SET AIName='', ScriptName='npc_eversong_partygoer' WHERE entry=17056;
UPDATE creature_addon SET emote=0 WHERE guid IN (59439,59448);
DELETE FROM creature_equip_template WHERE CreatureID=17056 AND ID=2;
INSERT INTO creature_equip_template (CreatureID,ID,ItemID1) VALUES (17056,2,2202);

-- Join the five legs of the AzerothCore guest route. Each table stop allows
-- time to turn, exchange emotes, and put away the drink before walking on.
UPDATE creature SET position_x=8679.53, position_y=-6342.7, position_z=56.014, orientation=6.23082, MovementType=2 WHERE guid=59444 AND id=17056;
UPDATE creature_addon SET waypointPathId=594440 WHERE guid=59444;
DELETE FROM waypoint_data WHERE id=594440;
INSERT INTO waypoint_data (id,point,position_x,position_y,position_z,orientation,delay) VALUES
(594440,1,8680.87,-6340.58,55.9354,NULL,0),
(594440,2,8685.87,-6338.58,55.9410,NULL,0),
(594440,3,8687.75,-6339.30,55.9354,4.50295,24000),
(594440,4,8689.35,-6332.73,55.9567,NULL,0),
(594440,5,8691.00,-6332.58,55.9595,5.14872,24000),
(594440,6,8681.17,-6329.51,55.9481,2.30383,24000),
(594440,7,8675.36,-6334.15,55.9327,3.12414,24000),
(594440,8,8678.71,-6342.52,55.9155,NULL,0),
(594440,9,8679.53,-6342.70,55.9140,6.23082,24000);
