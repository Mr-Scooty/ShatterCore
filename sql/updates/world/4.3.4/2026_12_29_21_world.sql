-- Battlezone. The tank at the southern end of the line starts a
-- personal ride. Leave the other two parked with their guns.
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=47732;
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (47452,47455,47772);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_siege_driver' WHERE `entry`=47734;
UPDATE `creature_template` SET `VehicleId`=1281,`ScriptName`='npc_uldum_siege_tank' WHERE `entry`=47743;
UPDATE `creature_template` SET `VehicleId`=1282,`ScriptName`='npc_uldum_siege_gun' WHERE `entry`=47744;
UPDATE `creature_template_addon` SET `auras`='89954' WHERE `entry`=47734;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=47732;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (47732,88851,1,0);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=18 AND `SourceGroup`=47732 AND `SourceEntry`=88851) OR
    (`SourceTypeOrReferenceId`=13 AND `SourceEntry`=88891);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(18,47732,88851,9,27990,0,'Siege Tank - Require Battlezone in progress'),
(13,7,88891,31,3,47385,'Fire Cannon - Only strike Decrepit Watchers');
DELETE FROM `spell_area` WHERE `spell`=88847 AND `area`=5602;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (88847,5602,27990,8,3);
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_blitzkrieg_initialize','spell_uldum_blitzkrieg_cannon');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(88851,'spell_uldum_blitzkrieg_initialize'),
(88891,'spell_uldum_blitzkrieg_cannon');

-- Active Watchers around the nine excavations. Their dormant counterparts
-- are partially buried in the ground in the two preceding phases.
DELETE FROM `creature` WHERE `guid` BETWEEN 9100098 AND 9100107 AND `id` IN (47734,47385);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(9100098,47734,1,5034,5602,324,-10689.7,1115.88,22.4032,4.8,30,0,0),
(9100099,47385,1,5034,5602,324,-10372,906,56.51,0.297,20,6,1),
(9100100,47385,1,5034,5602,324,-10628,882,31.28,0.227,20,6,1),
(9100101,47385,1,5034,5602,324,-10520,962,37.27,2.827,20,6,1),
(9100102,47385,1,5034,5602,324,-10364,1094,67.07,4.904,20,6,1),
(9100103,47385,1,5034,5602,324,-10284,1166,105.58,2.234,20,6,1),
(9100104,47385,1,5034,5602,324,-10588,1142,21.22,4.782,20,6,1),
(9100105,47385,1,5034,5602,324,-10468,1158,41.62,3.491,20,6,1),
(9100106,47385,1,5034,5602,324,-10588,1282,35.72,4.084,20,6,1),
(9100107,47385,1,5034,5602,324,-10480,1258,59.48,4.800,20,6,1);
DELETE FROM `creature_text` WHERE `CreatureID` IN (47734,47746);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 47734,0,`ID`-48012,`Text`,14,100,`ID`,'Siege Tank Driver - Call gunner'
FROM `broadcast_text` WHERE `ID` BETWEEN 48012 AND 48015;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 47746,CASE `ID` WHEN 48045 THEN 0 WHEN 48042 THEN 1 ELSE 2 END,0,`Text`,12,100,`ID`,'Siege Tank Driver - Battlezone'
FROM `broadcast_text` WHERE `ID` IN (48045,48042,48125);

-- Match the turret attachment on the parked machines. The server only
-- knows the seat offset in the DBC, not the model's attachment bone.
DELETE FROM `vehicle_seat_addon` WHERE `SeatEntry` IN (8998,8999);
INSERT INTO `vehicle_seat_addon` (`SeatEntry`,`SeatOffsetX`,`SeatOffsetZ`,`ExitParamZ`,`ExitParamValue`) VALUES
(8998,-3.1,5.0167,0,0),
(8999,0,0,-7.5,1);

-- The cannon does not engage the Watcher in melee combat. Avoid
-- regenerating a third of its health between each pair of shots.
UPDATE `creature_template` SET `RegenHealth`=0,`ArmorModifier`=2 WHERE `entry`=47385;
UPDATE `creature` SET `curhealth`=154980 WHERE `id`=47385 AND `guid` BETWEEN 9100099 AND 9100107;

-- The assassination attempt replaces the intact command post. Leave
-- the ships and camp services available outside the private ritual.
DELETE FROM `phase_area` WHERE `AreaId`=5700 AND `PhaseId`=325;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (5700,325,'Schnottz''s Hostel after Battlezone');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `ConditionValue1`=27990 AND
    ((`SourceGroup`=324 AND `SourceEntry` IN (5602,5700)) OR (`SourceGroup`=325 AND `SourceEntry`=5700));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,324,5602,47,27990,66,1,'Schnottz''s Landing - Until completing Battlezone'),
(26,324,5700,47,27990,66,1,'Schnottz''s Hostel - Until completing Battlezone'),
(26,325,5700,47,27990,66,0,'Schnottz''s Hostel - After completing Battlezone');
UPDATE `creature` SET `PhaseUseFlags`=2,`PhaseId`=312,`PhaseGroup`=0 WHERE `PhaseGroup`=532 AND `id` IN (47982,48273,48959,49525,49528) AND `map`=1;
UPDATE `gameobject` SET `PhaseUseFlags`=2,`PhaseId`=312,`PhaseGroup`=0 WHERE `PhaseGroup`=532 AND `id`=205385 AND `map`=1;
DELETE FROM `spell_target_position` WHERE `ID`=89113 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`) VALUES
(89113,0,1,-10681.6,920.4,29.7,3.73246);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_assassination_attempt';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89100,'spell_uldum_assassination_attempt');
UPDATE `creature_template` SET `ScriptName`='npc_uldum_assassination_attempt' WHERE `entry`=47911;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (47911,47918,47935);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=47918;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=47918;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(47918,0,0,54,100,11,89115,2,1,'Assassination Explosion - Just summoned - Cast Assassination Explosion');
UPDATE `creature_template_addon` SET `auras`='89150' WHERE `entry`=47935;
UPDATE `creature_template_addon` SET `auras`='81717 89186' WHERE `entry`=47940;
DELETE FROM `spell_area` WHERE `spell`=89153 AND `area` IN (5602,5700);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(89153,5602,27990,28187,66,9,3),
(89153,5700,27990,28187,66,9,3);

DELETE FROM `creature` WHERE `guid` BETWEEN 9100108 AND 9100113 AND `id` IN (47911,47940,47935);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100108,47911,1,5034,5602,324,-10675.3,929.936,26.3194,3.73246,30),
(9100109,47940,1,5034,5602,325,-10675.3,929.936,26.3194,3.73246,30),
(9100110,47935,1,5034,5602,325,-10667.6,929.065,29.9,3.73246,30),
(9100111,47935,1,5034,5602,325,-10679.1,934.543,35.4,3.73246,30),
(9100112,47935,1,5034,5602,325,-10668.4,918.813,30.21,3.73246,30),
(9100113,47935,1,5034,5602,325,-10681.6,920.4,29.7,3.73246,30);
