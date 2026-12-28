-- Harrison Jones and the Temple of Uldum
UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_at_ruins' WHERE `entry`=49151;
UPDATE `creature_template` SET `VehicleId`=1452,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_temple_camera' WHERE `entry`=50403;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry`=51187;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_coffer_beam';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (94392,'spell_uldum_coffer_beam');

-- After Brann emerges, keep the hand-in, Jones and the flare sites
-- separate from the hostile troops in the ruins.
DELETE FROM `phase_area` WHERE `AreaId`=5669 AND `PhaseId`=390;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (5669,390,'Ruins of Khintaset - The Coffer of Promise');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=390 AND `SourceEntry`=5669;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,390,5669,47,28612,66,'Ruins of Khintaset - Brann has emerged'),
(26,390,5669,47,28622,11,'Ruins of Khintaset - Three if by Air not yet rewarded');
DELETE FROM `creature` WHERE `guid` IN (9100215,9100216) AND `id` IN (49203,49204);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100215,49204,1,5034,5669,390,-9304,426,242.86,0.46,60),
(9100216,49203,1,5034,5669,390,-9296,426,242.86,2.68,60);
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry` IN (49204,49203);
DELETE FROM `spell_area` WHERE `spell`=91952 AND `area`=5669;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(91952,5669,28612,28622,66,11,3);

-- The pilot seat is eight yards below the origin of balloon model 32237.
UPDATE `creature_template` SET `VehicleId`=797 WHERE `entry`=50076;
DELETE FROM `creature_text` WHERE (`CreatureID`=49460 AND `GroupID` BETWEEN 0 AND 4)
 OR (`CreatureID`=49466 AND `GroupID` BETWEEN 0 AND 12)
 OR (`CreatureID`=51174 AND `GroupID` BETWEEN 0 AND 2);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 49460,CASE `ID` WHEN 49273 THEN 3 WHEN 49279 THEN 4 ELSE `ID`-49516 END,0,`Text`,12,100,`ID`,
'Harrison Jones - Temple of Uldum' FROM `broadcast_text` WHERE `ID` IN (49516,49517,49518,49273,49279)
UNION ALL
SELECT 49466,CASE WHEN `ID`>49500 THEN `ID`-49513 WHEN `ID`>=49274 THEN `ID`-49268 ELSE `ID`-49267 END,
0,`Text`,IF(`ID`>49500,14,12),100,`ID`,'Commander Schnottz - Temple of Uldum' FROM `broadcast_text`
WHERE `ID` BETWEEN 49267 AND 49272 OR `ID` BETWEEN 49274 AND 49278 OR `ID` IN (49524,49525)
UNION ALL
SELECT 51174,IF(`ID`=49523,0,`ID`-49528),0,`Text`,12,100,`ID`,
'Brann Bronzebeard - Temple of Uldum' FROM `broadcast_text` WHERE `ID` IN (49523,49529,49530);

-- The chest remains visible between the cutscenes while placing flares.
DELETE FROM `gameobject_addon` WHERE `guid`=9100110;
DELETE FROM `gameobject` WHERE `guid`=9100110 AND `id`=207292;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100110,207292,1,5034,5669,390,-9300,464,242.82,4.71239,-0.707107,0.707107,60,255,1);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (9100110,13,100);
