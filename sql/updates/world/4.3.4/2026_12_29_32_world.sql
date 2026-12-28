-- The Chamber of the Moon before and after Harrison arrives.
DELETE FROM `phase_area` WHERE `AreaId`=5672 AND `PhaseId` IN (351,352);
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5672,351,'Chamber of the Moon - Initial'),
(5672,352,'Chamber of the Moon - Pre-Fight');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (351,352) AND `SourceEntry`=5672;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,351,5672,47,28402,66,1,'Chamber - Schnottz So Fast unfinished'),
(26,352,5672,47,28402,66,0,'Chamber - Schnottz So Fast complete'),
(26,352,5672,1,94189,1,1,'Chamber - Harrison is not in the middle of his entrance'),
(26,352,5672,47,28403,66,1,'Chamber - Bad Datas unfinished');

-- The surviving troopers are wounded. Their sparring partners already
-- stand opposite them, the other guardians watch over the fallen.
UPDATE `creature_template` SET `RegenHealth`=0,`ScriptName`='npc_uldum_chamber_trooper' WHERE `entry`=48668;
UPDATE `creature` SET `PhaseId`=351,`spawntimesecs`=60 WHERE `id` IN (48668,48518,48534) AND `areaId`=5672 AND `map`=1;
UPDATE `creature` SET `curhealth`=76715 WHERE `id`=48668 AND `areaId`=5672 AND `map`=1;

UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_arrival',`VehicleId`=1528,`flags_extra`=`flags_extra`|128 WHERE `entry`=50405;
DELETE FROM `creature` WHERE `guid`=9100204 AND `id`=48528;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100204,48528,1,5034,5672,352,-8866,202,-21.77,4.01426,60);
