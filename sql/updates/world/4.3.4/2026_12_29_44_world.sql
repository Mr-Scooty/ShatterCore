-- The Heart of the Matter. Brann sets off for the Halls as soon
-- as a player accepts. The hand-in remains inside the instance.
UPDATE `spell_area` SET `quest_end`=28654,`quest_end_status`=1 WHERE `spell`=92359 AND `area`=5596 AND `quest_start`=28633;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_brann_with_discs' WHERE `entry`=49351;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_brann_departure' WHERE `entry`=49468;
DELETE FROM `creature_text` WHERE `CreatureID`=49468 AND `GroupID` BETWEEN 0 AND 5;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 49468,CASE `ID` WHEN 49647 THEN 0 WHEN 49651 THEN 1 WHEN 49659 THEN 2 WHEN 49660 THEN 3 WHEN 49662 THEN 4 ELSE 5 END,
0,`Text`,12,100,`ID`,'Brann Bronzebeard - The Heart of the Matter'
FROM `broadcast_text` WHERE `ID` IN (49647,49651,49659,49660,49662,49663);
