-- Normal Deadmines. Keep the existing Mining Powder death spells and model change (IDs 0-2).
DELETE FROM `smart_scripts` WHERE `entryorguid`=48284 AND `source_type`=0 AND `id` IN (3,4,5);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_flags`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(48284,0,3,25,2,8,0,1,'Mining Powder - On Reset - Set Passive'),
(48284,0,4,25,2,21,0,1,'Mining Powder - On Reset - Disable Combat Movement'),
(48284,0,5,25,2,20,0,1,'Mining Powder - On Reset - Disable Auto Attack');
