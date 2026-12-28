-- Two Tents. The parked vehicle is a different creature from the player's ride.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_sullah_oasis' WHERE `entry`=48203;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_sullah_caravan',`VehicleId`=1527,`unit_flags`=33554688 WHERE `entry`=50476;

DELETE FROM `creature_text` WHERE `CreatureID`=48402;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48402,FIELD(`ID`,48610,48648,48614,48615,48617,48619,48621,48649,50571)-1,0,`Text`,12,100,`ID`,'Sullah - Two Tents'
FROM `broadcast_text` WHERE `ID` IN (48610,48648,48614,48615,48617,48619,48621,48649,50571);

DELETE FROM `creature` WHERE `guid`=9100129 AND `id`=48431;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100129,48431,1,5034,5673,169,-8931,608,151.26,0,60);
UPDATE `creature_template_addon` SET `auras`='89304' WHERE `entry`=48431;
DELETE FROM `spell_area` WHERE `spell`=89981 AND `area`=5673;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(89981,5673,28274,66,3);
