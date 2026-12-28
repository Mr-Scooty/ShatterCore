-- The Twilight Plot. The Cryptomancers at the three binding sites channel
-- until engaged. Creature addons restore those visuals on return home.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (44847,44849,44855);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (44847,44849,44855);
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(44847,0,0,0,3000,5000,8000,11000,11,79878,0,2,'Twilight Armsman - In Combat - Bloodthirst'),
(44847,1,0,0,6000,8000,9000,12000,11,15496,0,2,'Twilight Armsman - In Combat - Cleave'),
(44849,0,0,0,2000,4000,7000,10000,11,57846,0,2,'Twilight Crusher - In Combat - Heroic Strike'),
(44849,1,0,0,5000,8000,11000,14000,11,79881,0,2,'Twilight Crusher - In Combat - Slam'),
(44849,2,2,1,0,30,0,0,11,63227,0,1,'Twilight Crusher - At 30% Health - Enrage'),
(44855,0,4,0,0,0,0,0,28,83809,0,1,'Twilight Cryptomancer - On Aggro - Stop Air Channel'),
(44855,1,4,0,0,0,0,0,28,83810,0,1,'Twilight Cryptomancer - On Aggro - Stop Water Channel'),
(44855,2,4,0,0,0,0,0,28,83811,0,1,'Twilight Cryptomancer - On Aggro - Stop Fire Channel'),
(44855,3,4,0,0,0,0,0,11,79849,34,1,'Twilight Cryptomancer - On Aggro - Molten Armor if missing'),
(44855,4,0,0,0,0,3000,4000,11,79854,64,2,'Twilight Cryptomancer - In Combat - Fireball'),
(44855,5,9,0,0,8,13000,15000,11,79857,0,1,'Twilight Cryptomancer - At Close Range - Blast Wave');

-- Restore the matching localized broadcasts, including Kaul's idle yells.
UPDATE `creature_text` SET `BroadcastTextId`=44923 WHERE `CreatureID`=44839 AND `GroupID`=0 AND `ID`=0;
UPDATE `creature_text` SET `BroadcastTextId`=IF(`GroupID`=0,44974,44977+`GroupID`)
WHERE `CreatureID`=44835 AND `GroupID` BETWEEN 0 AND 3 AND `ID`=0;
DELETE FROM `creature_text` WHERE `CreatureID`=44835 AND `GroupID`=4;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 44835,4,IF(`ID`<44945,`ID`-44941,`ID`-44943),`Text`,14,100,`ID`,'Haethen Kaul - Idle'
FROM `broadcast_text` WHERE `ID` IN (44941,44942,44943,44944,44947,44948,44949,44950);
