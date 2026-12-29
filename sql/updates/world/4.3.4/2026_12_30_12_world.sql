-- The ordinary Rock Borers in the tunnel use the bleed without the
-- emerge and summon logic that belongs to the Corborus adds (43917).
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=42845;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=42845 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(42845,0,0,0,100,2,17000,17000,17000,17000,11,80028,2,'Rock Borer - In combat - Cast Rock Bore (Normal)');
