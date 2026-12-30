-- Both Riverpaw camps provide the clue. Match the existing scout's quest-only roll.
DELETE FROM creature_loot_template WHERE Entry = 117 AND Item = 57755;
INSERT INTO creature_loot_template (Entry,Item,Chance,QuestRequired,LootMode,MinCount,MaxCount,Comment)
VALUES (117,57755,29,1,1,1,1,'Riverpaw Gnoll - Riverpaw Gnoll Clue');

-- Old Murk-Eye patrols the Longshore. Keep a single spawn and its quest respawn group.
DELETE FROM spawn_group WHERE groupId = 2 AND spawnType = 0 AND spawnId = 274183;
DELETE FROM creature WHERE guid = 274183 AND id = 391 AND map = 0;
UPDATE creature SET MovementType = 2 WHERE guid = 274200 AND id = 391 AND map = 0;
INSERT INTO creature_addon (guid,waypointPathId) VALUES (274200,2742000)
ON DUPLICATE KEY UPDATE waypointPathId = 2742000;

-- Adapted from AzerothCore path 864910. Remove the repeated point and closing
-- duplicate, and use heights from the build 15595 map.
DELETE FROM waypoint_data WHERE id = 2742000;
INSERT INTO waypoint_data (id,point,position_x,position_y,position_z) VALUES
(2742000,1,-11391.3,1802.18,7.857),
(2742000,2,-11399.1,1794,7.923),
(2742000,3,-11396.7,1784.32,8.192),
(2742000,4,-11391.3,1779.66,8.895),
(2742000,5,-11372.8,1782.57,8.535),
(2742000,6,-11356.2,1796.6,8.895),
(2742000,7,-11350.3,1823.51,7.926),
(2742000,8,-11321.7,1901.96,10.715),
(2742000,9,-11262.6,1967.07,9.891),
(2742000,10,-11216.7,1991.46,10.089),
(2742000,11,-11192.8,1996.14,12.028),
(2742000,12,-11114.3,2017.5,5.141),
(2742000,13,-11086.1,2043.86,2.188),
(2742000,14,-11037.5,2059.2,7.704),
(2742000,15,-10997.1,2069.65,7.336),
(2742000,16,-10961.7,2066.97,9.933),
(2742000,17,-10939.8,2081.02,9.949),
(2742000,18,-10940.9,2093.35,6.662),
(2742000,19,-10952.9,2096.83,5.09),
(2742000,20,-10974.5,2090.23,4.297),
(2742000,21,-10996.4,2080.58,3.622),
(2742000,22,-11048.6,2062.67,5.054),
(2742000,23,-11084.2,2026.62,6.12),
(2742000,24,-11144.1,2021.19,3.848),
(2742000,25,-11173.4,1999.28,9.809),
(2742000,26,-11193.8,1995.28,12.069),
(2742000,27,-11225.6,1989.07,9.559),
(2742000,28,-11274.5,1954.77,11.601),
(2742000,29,-11303.4,1934.54,9.078),
(2742000,30,-11334.3,1888.53,9.067),
(2742000,31,-11354.1,1848.84,5.446),
(2742000,32,-11359.6,1831.58,6.581);
