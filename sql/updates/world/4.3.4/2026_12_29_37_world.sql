-- Match the camera seats to the corresponding named CameraMode records
-- in build 15595. These also carry the shot-specific fields of view.
UPDATE `creature_template` SET `VehicleId`=1423 WHERE `entry`=50392; -- Ignition
UPDATE `creature_template` SET `VehicleId`=1425 WHERE `entry`=50408; -- Firing Squad
UPDATE `creature_template` SET `VehicleId`=1432 WHERE `entry`=50407; -- Security Alert
UPDATE `creature_template` SET `VehicleId`=1437 WHERE `entry`=50406; -- Shroud of the Makers
UPDATE `creature_template` SET `VehicleId`=1441 WHERE `entry`=50405; -- Schnottz So Fast
UPDATE `creature_template` SET `VehicleId`=1449 WHERE `entry`=50404; -- I'll Do It By Hand
