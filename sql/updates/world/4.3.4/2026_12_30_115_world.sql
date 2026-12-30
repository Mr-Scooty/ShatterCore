-- Sentinel patrols at An'daroth and An'owyn. The two infiltrator
-- circuits in this world use different spawn IDs from AzerothCore. Keep
-- those patrols and their starting locations, and restore their missing
-- stops. The other patrol (859390) and combat scripts remain independent.
UPDATE creature SET position_x=7958.76,position_y=-6474.95,position_z=51.123,orientation=4.3344,MovementType=2,wander_distance=0
 WHERE guid=82157 AND id=17210;
INSERT INTO creature_addon (guid,waypointPathId,SheathState) VALUES (82157,821570,1)
 ON DUPLICATE KEY UPDATE waypointPathId=821570;
UPDATE creature SET MovementType=0,wander_distance=0 WHERE guid IN (85872,85940) AND id=16333;

-- Routes and pauses adapted from AzerothCore's Sentinel Leader (821570)
-- and Sentinel Infiltrators (841030 and 859400), starting near each spawn.
DELETE FROM waypoint_data WHERE id IN (821570,858100,858760);
INSERT INTO waypoint_data (id,point,position_x,position_y,position_z,delay) VALUES
(821570,1,7958.01,-6470.88,50.9443,0),
(821570,2,7963.14,-6467.64,50.8762,10000),
(821570,3,7966.43,-6472.37,51.0012,0),
(821570,4,7963.53,-6478.24,51.3762,0),
(821570,5,7964.72,-6480.12,51.5597,10000),
(821570,6,7963.53,-6478.24,51.3762,0),
(821570,7,7976.1,-6469.89,53.2639,0),
(821570,8,8002.71,-6453.97,61.8719,10000),
(821570,9,8009,-6465.24,61.9048,10000),
(821570,10,8000.41,-6477.86,60.2916,0),
(821570,11,7987.67,-6500.09,56.5199,0),
(821570,12,7970.63,-6514.91,56.4342,0),
(821570,13,7972.71,-6530.41,58.318,0),
(821570,14,7976.98,-6549.6,59.3862,10000),
(821570,15,7979.34,-6541.12,59.5416,10000),
(821570,16,7958.33,-6507.34,49.4081,0),
(821570,17,7959.67,-6474.95,51.1824,0),
(821570,18,7948.72,-6470.45,50.8762,10000),
(858100,1,6827.64,-7219.51,26.3112,0),
(858100,2,6825.39,-7224.58,27.062,12000),
(858100,3,6816.27,-7204.93,24.2973,0),
(858100,4,6820.12,-7177.58,26.0975,0),
(858100,5,6810.17,-7151.38,38.6809,0),
(858100,6,6792.03,-7136.48,44.5483,0),
(858100,7,6776.73,-7139,48.2502,0),
(858100,8,6768.69,-7146.42,49.5818,12000),
(858100,9,6791.62,-7135.76,45.0779,0),
(858100,10,6818.64,-7167.73,29.3822,0),
(858100,11,6833.02,-7162.56,27.2806,0),
(858100,12,6835.92,-7143.69,30.149,12000),
(858100,13,6834.92,-7164.4,26.965,0),
(858100,14,6836.74,-7175.28,26.3803,0),
(858100,15,6825.84,-7187.74,24.5661,0),
(858100,16,6813.73,-7177.99,25.7829,0),
(858100,17,6800.16,-7180.82,25.9079,0),
(858100,18,6788.25,-7196.33,25.8941,0),
(858100,19,6782.38,-7196.31,25.8968,25000),
(858100,20,6785.78,-7196.17,25.7725,0),
(858100,21,6801.97,-7180.11,25.9079,0),
(858100,22,6818.52,-7178.74,25.7829,0),
(858100,23,6822.18,-7189.31,24.1579,0),
(858100,24,6841.89,-7191.37,26.7598,0),
(858100,25,6846.77,-7184.61,27.4385,12000),
(858100,26,6846.74,-7212.1,27.7392,0),
(858760,1,6813.24,-7160.65,34.144,0),
(858760,2,6796.02,-7137.77,44.0469,0),
(858760,3,6775.76,-7138.92,48.6207,0),
(858760,4,6774.41,-7148.7,49.0578,25000),
(858760,5,6784.54,-7136.45,45.4385,0),
(858760,6,6795.36,-7137.13,44.0576,0),
(858760,7,6800.26,-7147.76,40.008,0),
(858760,8,6795.13,-7167.74,32.0303,0),
(858760,9,6794.27,-7190.41,25.8968,0),
(858760,10,6790.95,-7200.55,25.7716,12000),
(858760,11,6789.86,-7191,25.8968,0),
(858760,12,6781.52,-7187.81,25.8815,12000),
(858760,13,6789.18,-7193.56,25.8968,0),
(858760,14,6801.36,-7179.81,25.9079,0),
(858760,15,6812.85,-7176.31,25.7829,0),
(858760,16,6818.85,-7192.08,24.1579,0),
(858760,17,6814.84,-7203.17,24.5073,0),
(858760,18,6819.7,-7216.16,25.4842,0),
(858760,19,6814.96,-7219.83,26.6579,12000),
(858760,20,6816.33,-7196.02,24.1545,0),
(858760,21,6828.64,-7189.91,24.6571,0),
(858760,22,6830.43,-7178.81,26.0329,12000),
(858760,23,6820.86,-7177.13,26.52,0);

-- The stationary sentry runs the exchange, so there is no salute to
-- an empty post. Use the nearest living patrol within speaking distance.
DELETE FROM smart_scripts WHERE (source_type=0 AND ((entryorguid=17210 AND id BETWEEN 3 AND 9) OR (entryorguid=16333 AND id BETWEEN 3 AND 10)))
 OR (source_type=9 AND entryorguid IN (1633000,1633300));
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,action_type,action_param1,target_type,target_param1,target_param2,comment) VALUES
(17210,0,3,40,100,2,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(17210,0,4,40,100,5,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(17210,0,5,40,100,8,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(17210,0,6,40,100,9,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(17210,0,7,40,100,14,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(17210,0,8,40,100,15,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(17210,0,9,40,100,18,821570,80,1633000,19,16330,5,'Sentinel Leader - On patrol stop - Signal nearby sentry'),
(16333,0,3,40,100,2,858100,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,4,40,100,8,858100,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,5,40,100,12,858100,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,6,40,100,25,858100,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,7,40,100,10,858760,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,8,40,100,12,858760,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,9,40,100,19,858760,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(16333,0,10,40,100,22,858760,80,1633300,19,16333,4,'Sentinel Infiltrator - On patrol stop - Signal nearby sentry'),
(1633000,9,0,0,100,0,0,5,66,19,17210,5,'Sentinel Spy - Patrol stop - Patrol salutes'),
(1633000,9,1,0,100,0,0,5,66,1,0,0,'Sentinel Spy - Patrol stop - Sentry salutes'),
(1633000,9,2,0,100,5000,5000,5,6,19,17210,5,'Sentinel Spy - Patrol stop - Patrol asks'),
(1633000,9,3,0,100,1000,1000,5,1,1,0,0,'Sentinel Spy - Patrol stop - Sentry talks'),
(1633300,9,0,0,100,0,0,5,66,19,16333,4,'Sentinel Infiltrator - Patrol stop - Patrol salutes'),
(1633300,9,1,0,100,0,0,5,66,1,0,0,'Sentinel Infiltrator - Patrol stop - Sentry salutes'),
(1633300,9,2,0,100,2000,2000,5,1,1,0,0,'Sentinel Infiltrator - Patrol stop - Sentry talks'),
(1633300,9,3,0,100,2000,2000,5,6,19,16333,4,'Sentinel Infiltrator - Patrol stop - Patrol asks'),
(1633300,9,4,0,100,1000,1000,5,5,1,0,0,'Sentinel Infiltrator - Patrol stop - Sentry exclaims'),
(1633300,9,5,0,100,3000,3000,5,66,19,16333,4,'Sentinel Infiltrator - Patrol stop - Patrol salutes'),
(1633300,9,6,0,100,0,0,5,66,1,0,0,'Sentinel Infiltrator - Patrol stop - Sentry salutes');
