-- Battered Red Drake. The original two chains supply the flight path for
-- both difficulties. Keep their heroic velocities intact. The normal
-- distances and recorded durations are 1782 yd / 89.126 s and 160 yd / 5.328 s.
DELETE FROM `script_spline_chain_waypoints` WHERE `entry`=39294 AND `chainId` IN (3,4);
DELETE FROM `script_spline_chain_meta` WHERE `entry`=39294 AND `chainId` IN (3,4);
INSERT INTO `script_spline_chain_meta` (`entry`,`chainId`,`splineId`,`expectedDuration`,`msUntilNext`,`velocity`)
SELECT `entry`,`chainId`+2,`splineId`,`expectedDuration`,`msUntilNext`,IF(`chainId`=1,20,30)
FROM `script_spline_chain_meta` WHERE `entry`=39294 AND `chainId` IN (1,2);
INSERT INTO `script_spline_chain_waypoints` (`entry`,`chainId`,`splineId`,`wpId`,`x`,`y`,`z`)
SELECT `entry`,`chainId`+2,`splineId`,`wpId`,`x`,`y`,`z`
FROM `script_spline_chain_waypoints` WHERE `entry`=39294 AND `chainId` IN (1,2);
