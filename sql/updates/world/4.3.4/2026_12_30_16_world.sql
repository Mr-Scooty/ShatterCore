-- Stonecore patrols have their own waypoint addons. Those replace the
-- template addons, including the melee procs on the stationary spawns.
-- On normal, restore a missing passive on spawn and after evading.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=43662;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND (`entryorguid`,`id`) IN ((42692,2),(43662,0));
INSERT INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(42692,0,2,25,100,2,11,80222,34,1,'Stonecore Bruiser - On reset - Cast Beat Down if missing (Normal)'),
(43662,0,0,25,100,2,11,81710,34,1,'Unbound Earth Rager - On reset - Cast Fracture if missing (Normal)');
