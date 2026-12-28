-- Muyoh calls the party back to the entrance when the fourth Fanglord falls.
UPDATE `creature_text` SET `TextRange`=3 WHERE `CreatureID`=3678 AND `GroupID`=0;

-- Let the Druid of the Fang heal the injured unit selected by event 74.
UPDATE `smart_scripts` SET `event_param3`=40, `target_type`=7
WHERE `entryorguid`=3840 AND `source_type`=0 AND `event_type`=74 AND `action_param1`=23381;
UPDATE `smart_scripts` SET `target_param1`=30
WHERE `entryorguid`=3840 AND `source_type`=0 AND `action_param1`=8040;

-- The Dreadfang's spell1 is Terrify. Its melee AI never casts it.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=5056;
DELETE FROM `smart_scripts` WHERE `entryorguid`=5056 AND `source_type`=0 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(5056,0,2,8000,12000,18000,25000,11,7399,2,'Deviate Dreadfang - In Combat - Cast Terrify');
