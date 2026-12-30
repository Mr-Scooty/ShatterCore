-- Retire Mack's dialogue and emotes with his former patrol (944840).
-- Donna's actions 3 and 4 are also used by another patrol.
DELETE FROM waypoint_scripts WHERE id BETWEEN 451 AND 454 AND guid BETWEEN 495 AND 501;

-- Hatchet Hills. The Silvermoon messenger approaches the three commanders
-- outside Zul'Aman, waits for the council's answer, then returns up the road.
-- Use the existing build's localized broadcasts and their original emotes.
DELETE FROM creature_text WHERE ID=0 AND ((CreatureID=53072 AND GroupID<3) OR (CreatureID=53067 AND GroupID<4)
 OR (CreatureID=53068 AND GroupID<7) OR (CreatureID=53069 AND GroupID<6));
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,BroadcastTextId,comment)
SELECT s.speaker,s.lineId,0,COALESCE(NULLIF(b.Text,''),b.Text1),12,b.LanguageID,100,b.EmotesID,b.ID,'Hatchet Hills - Council outside Zul''Aman'
FROM (
    SELECT 53072 AS speaker, 0 AS lineId, 51668 AS broadcastId UNION ALL
    SELECT 53072, 1, 51669 UNION ALL
    SELECT 53067, 0, 51670 UNION ALL
    SELECT 53068, 0, 51671 UNION ALL
    SELECT 53068, 1, 51672 UNION ALL
    SELECT 53072, 2, 51673 UNION ALL
    SELECT 53068, 2, 51674 UNION ALL
    SELECT 53068, 3, 51675 UNION ALL
    SELECT 53069, 0, 51676 UNION ALL
    SELECT 53069, 1, 51677 UNION ALL
    SELECT 53067, 1, 51678 UNION ALL
    SELECT 53069, 2, 51679 UNION ALL
    SELECT 53068, 4, 51680 UNION ALL
    SELECT 53069, 3, 51681 UNION ALL
    SELECT 53069, 4, 51682 UNION ALL
    SELECT 53067, 2, 51683 UNION ALL
    SELECT 53068, 5, 51684 UNION ALL
    SELECT 53069, 5, 51685 UNION ALL
    SELECT 53067, 3, 51686 UNION ALL
    SELECT 53068, 6, 51687
) s JOIN broadcast_text b ON b.ID=s.broadcastId;

UPDATE creature_template SET AIName='SmartAI' WHERE entry=53072;
UPDATE creature SET MovementType=2,wander_distance=0 WHERE guid=250969 AND id=53072 AND map=530;
INSERT INTO creature_addon (guid,waypointPathId,SheathState) VALUES (250969,2509690,1)
 ON DUPLICATE KEY UPDATE waypointPathId=2509690;
DELETE FROM waypoint_data WHERE id=2509690;
INSERT INTO waypoint_data (id,point,position_x,position_y,position_z,orientation,delay) VALUES
(2509690,1,6804.63,-7717.76,126.696,NULL,0),
(2509690,2,6796.43,-7713.24,126.835,NULL,0),
(2509690,3,6788.23,-7708.72,127.162,3.92,122000),
(2509690,4,6796.43,-7713.24,126.835,NULL,0),
(2509690,5,6804.63,-7717.76,126.696,NULL,0),
(2509690,6,6812.83,-7722.28,125.766,2.559,170000);

-- A single shared conversation per visit. Leave time for the last line
-- before the messenger heads back. Delays approximate the spoken exchanges.
DELETE FROM smart_scripts WHERE (entryorguid=53072 AND source_type=0 AND id=0) OR (entryorguid=5307200 AND source_type=9);
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,action_type,action_param1,target_type,target_param1,target_param2,comment) VALUES
(53072,0,0,40,100,3,2509690,80,5307200,1,0,0,'Silvermoon Messenger - Reach the commanders - Begin council'),
(5307200,9,0,0,100,1500,1500,84,0,1,0,0,'Hatchet Hills - Silvermoon Messenger - Broadcast 51668'),
(5307200,9,1,0,100,4100,4100,84,1,1,0,0,'Hatchet Hills - Silvermoon Messenger - Broadcast 51669'),
(5307200,9,2,0,100,5900,5900,84,0,19,53067,12,'Hatchet Hills - Vereesa Windrunner - Broadcast 51670'),
(5307200,9,3,0,100,7100,7100,84,0,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51671'),
(5307200,9,4,0,100,2100,2100,84,1,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51672'),
(5307200,9,5,0,100,9900,9900,84,2,1,0,0,'Hatchet Hills - Silvermoon Messenger - Broadcast 51673'),
(5307200,9,6,0,100,5800,5800,84,2,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51674'),
(5307200,9,7,0,100,5800,5800,84,3,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51675'),
(5307200,9,8,0,100,6400,6400,84,0,19,53069,12,'Hatchet Hills - Vol''jin - Broadcast 51676'),
(5307200,9,9,0,100,6000,6000,84,1,19,53069,12,'Hatchet Hills - Vol''jin - Broadcast 51677'),
(5307200,9,10,0,100,5700,5700,84,1,19,53067,12,'Hatchet Hills - Vereesa Windrunner - Broadcast 51678'),
(5307200,9,11,0,100,2600,2600,84,2,19,53069,12,'Hatchet Hills - Vol''jin - Broadcast 51679'),
(5307200,9,12,0,100,5600,5600,84,4,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51680'),
(5307200,9,13,0,100,4800,4800,84,3,19,53069,12,'Hatchet Hills - Vol''jin - Broadcast 51681'),
(5307200,9,14,0,100,3900,3900,84,4,19,53069,12,'Hatchet Hills - Vol''jin - Broadcast 51682'),
(5307200,9,15,0,100,8500,8500,84,2,19,53067,12,'Hatchet Hills - Vereesa Windrunner - Broadcast 51683'),
(5307200,9,16,0,100,5800,5800,84,5,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51684'),
(5307200,9,17,0,100,4100,4100,84,5,19,53069,12,'Hatchet Hills - Vol''jin - Broadcast 51685'),
(5307200,9,18,0,100,6600,6600,84,3,19,53067,12,'Hatchet Hills - Vereesa Windrunner - Broadcast 51686'),
(5307200,9,19,0,100,6400,6400,84,6,19,53068,12,'Hatchet Hills - Halduron Brightwing - Broadcast 51687');
