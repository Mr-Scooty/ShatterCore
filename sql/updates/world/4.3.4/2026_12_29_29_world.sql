-- At the Obelisk of the Moon either assignment can be finished first.
-- Alert the guards only once both objectives are done.
DELETE FROM `phase_area` WHERE `AreaId`=5668 AND `PhaseId` IN (337,347,338);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5668,337,'Obelisk of the Moon - Chapter 1'),
(5668,347,'Obelisk of the Moon - Chapter 2'),
(5668,338,'Obelisk of the Moon - Final');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (337,347,338) AND `SourceEntry`=5668;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,337,5668,0,47,28271,66,1,'Excavations - Reduced Productivity unfinished'),
(26,337,5668,1,47,28272,66,1,'Excavations - Missing Pieces unfinished'),
(26,347,5668,0,47,28271,66,0,'Alert - Reduced Productivity complete'),
(26,347,5668,0,47,28272,66,0,'Alert - Missing Pieces complete'),
(26,347,5668,0,47,28367,66,1,'Alert - Shroud of the Makers unfinished'),
(26,347,5668,0,1,94052,1,1,'Alert - hide guards during the security alert'),
(26,338,5668,0,47,28367,66,0,'Explosion - Shroud of the Makers complete');
UPDATE `creature` SET `PhaseId`=337 WHERE `map`=1 AND `areaId`=5668 AND `id` IN (48204,48205,48214,48374);
UPDATE `gameobject` SET `PhaseId`=337 WHERE `map`=1 AND `areaId`=5668 AND `id`=207124;

-- Use the fourth seat for Ride Camera, keep the beam target invisible.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_moon_camera',`VehicleId`=1528,`flags_extra`=`flags_extra`|128 WHERE `entry`=50407;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry`=51114;
DELETE FROM `creature_text` WHERE `CreatureID`=50661 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 50661,0,0,`Text`,14,100,`ID`,'Schnottz Overseer - Security Alert'
FROM `broadcast_text` WHERE `ID`=4142;

-- Three copies of the same parked fighter overlap within a quarter yard.
-- Retain 264117 and the other two aircraft.
DELETE FROM `creature` WHERE `id`=48214 AND `map`=1 AND `guid` IN (264289,264414);
