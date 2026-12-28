-- By the Light of the Stars. Putting Sapphire Spectacles in the bags
-- casts Sapphire Sight. Reapply it when re-entering the chamber.
DELETE FROM `spell_area` WHERE `area`=5431 AND `spell`=85697;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(85697,5431,27549,10,3);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=28 AND `SourceGroup`=85697 AND `SourceEntry`=5431;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(28,85697,5431,2,61509,1,'Sapphire Sight - Requires Sapphire Spectacles in the bags');

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_aggro_protectors';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (85688,'spell_uldum_aggro_protectors');
DELETE FROM `creature_text` WHERE `CreatureID`=45949 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 45949,0,l.line,b.`Text`,12,100,b.`ID`,'Indentured Protector' FROM (
    SELECT 0 line,46044 msg UNION ALL
    SELECT 1,46045 UNION ALL
    SELECT 2,46048 UNION ALL
    SELECT 3,46050 UNION ALL
    SELECT 4,46051 UNION ALL
    SELECT 5,46052
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;

-- The original eight visible sentries remain in the room. The
-- spectacles reveal more sentries and the floating lights (type 15).
DELETE FROM `creature_queststarter` WHERE `id`=45874 AND `quest`=27549;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (45874,27549);
UPDATE `creature` SET `wander_distance`=6,`MovementType`=1 WHERE `id`=45949 AND `areaId`=5431;
DELETE FROM `creature_addon` WHERE `guid` BETWEEN 9100031 AND 9100042;
DELETE FROM `creature` WHERE `guid` BETWEEN 9100031 AND 9100042 AND `id`=45949;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(9100031,45949,1,5034,5431,169,-9195,-1485,-172.56,3.9419,120,6,1),
(9100032,45949,1,5034,5431,169,-9170,-1410,-170.91,4.1457,120,6,1),
(9100033,45949,1,5034,5431,169,-9100,-1490,-169.196,3.5146,120,6,1),
(9100034,45949,1,5034,5431,169,-9155,-1560,-170.91,3.0757,120,6,1),
(9100035,45949,1,5034,5431,169,-9105,-1615,-169.23,2.7633,120,6,1),
(9100036,45949,1,5034,5431,169,-9175,-1690,-170.91,2.1314,120,6,1),
(9100037,45949,1,5034,5431,169,-9220,-1710,-169.26,1.8262,120,6,1),
(9100038,45949,1,5034,5431,169,-9235,-1630,-172.56,1.8964,120,6,1),
(9100039,45949,1,5034,5431,169,-9305,-1690,-170.91,1.2600,120,6,1),
(9100040,45949,1,5034,5431,169,-9120,-1430,-170.91,3.8589,120,6,1),
(9100041,45949,1,5034,5431,169,-9130,-1690,-170.91,2.3338,120,6,1),
(9100042,45949,1,5034,5431,169,-9250,-1405,-170.91,4.6382,120,6,1);
INSERT INTO `creature_addon` (`guid`,`auras`)
SELECT `guid`,'17327 85096' FROM `creature` WHERE `guid` BETWEEN 9100031 AND 9100042 AND `id`=45949;

DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 9100020 AND 9100043;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9100020 AND 9100043 AND `id`=205582;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100020,205582,1,5034,5431,169,-9185,-1480,-171.36,0,1,60,255,1),
(9100021,205582,1,5034,5431,169,-9190,-1465,-169.534,0,1,60,255,1),
(9100022,205582,1,5034,5431,169,-9175,-1495,-171.36,0,1,60,255,1),
(9100023,205582,1,5034,5431,169,-9160,-1420,-169.704,0,1,60,255,1),
(9100024,205582,1,5034,5431,169,-9110,-1500,-168.509,0,1,60,255,1),
(9100025,205582,1,5034,5431,169,-9165,-1575,-170.086,0,1,60,255,1),
(9100026,205582,1,5034,5431,169,-9105,-1600,-168.031,0,1,60,255,1),
(9100027,205582,1,5034,5431,169,-9190,-1685,-169.677,0,1,60,255,1),
(9100028,205582,1,5034,5431,169,-9215,-1695,-169.71,0,1,60,255,1),
(9100029,205582,1,5034,5431,169,-9230,-1615,-171.36,0,1,60,255,1),
(9100030,205582,1,5034,5431,169,-9320,-1690,-169.71,0,1,60,255,1),
(9100031,205582,1,5034,5431,169,-9125,-1440,-169.71,0,1,60,255,1),
(9100032,205582,1,5034,5431,169,-9120,-1680,-169.71,0,1,60,255,1),
(9100033,205582,1,5034,5431,169,-9240,-1390,-168.037,0,1,60,255,1),
(9100034,205582,1,5034,5431,169,-9435,-1685,-168.038,0,1,60,255,1),
(9100035,205582,1,5034,5431,169,-9415,-1655,-168.02,0,1,60,255,1),
(9100036,205582,1,5034,5431,169,-9330,-1605,-171.36,0,1,60,255,1),
(9100037,205582,1,5034,5431,169,-9370,-1385,-167.931,0,1,60,255,1),
(9100038,205582,1,5034,5431,169,-9340,-1395,-168.053,0,1,60,255,1),
(9100039,205582,1,5034,5431,169,-9285,-1460,-168.997,0,1,60,255,1),
(9100040,205582,1,5034,5431,169,-9230,-1415,-169.71,0,1,60,255,1),
(9100041,205582,1,5034,5431,169,-9315,-1515,-168.235,0,1,60,255,1),
(9100042,205582,1,5034,5431,169,-9395,-1390,-168.018,0,1,60,255,1),
(9100043,205582,1,5034,5431,169,-9130,-1610,-169.71,0,1,60,255,1);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`)
SELECT `guid`,15,100 FROM `gameobject` WHERE `guid` BETWEEN 9100020 AND 9100043 AND `id`=205582;

-- The staff and the Watchers have separate placements before and
-- after the throw. Remove the second set once the statues fall.
UPDATE `creature_template` SET `VehicleId`=1099,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_staff_camera' WHERE `entry`=45309;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry`=45281;
UPDATE `creature_template_addon` SET `auras`='83702 84756' WHERE `entry`=45316;
UPDATE `creature_template_addon` SET `auras`='84660 84756' WHERE `entry`=45291;
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry`=45307;
DELETE FROM `creature` WHERE `guid`=9100043 AND `id`=45307;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100043,45307,1,5034,5431,169,-9261.81,-1552.86,-142.94,6.23,60);
DELETE FROM `spell_area` WHERE `area`=5431 AND `spell` IN (85015,84758);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`,`flags`) VALUES
(85015,5431,27196,66,27549,11,3),
(84758,5431,27549,64,27431,9,3);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_reveal_watchers';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (84625,'spell_uldum_reveal_watchers');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=84602;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,84602,31,3,45281,'Harrison Throw Staff - Staff target');
DELETE FROM `creature_text` WHERE `CreatureID`=45275 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 45275,0,0,`Text`,12,100,`ID`,'By the Light of the Stars' FROM `broadcast_text` WHERE `ID`=45503;
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (45291,45307);
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES
(45291,0,0,1,1),(45307,0,0,1,1);
UPDATE `gameobject_addon` SET `invisibilityType`=13,`invisibilityValue`=100 WHERE `guid`=205975;
