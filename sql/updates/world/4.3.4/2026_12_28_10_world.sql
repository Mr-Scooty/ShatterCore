-- Lost City of the Tol'vir, outdoor prison. Use the rooftop quest POI by
-- Siamat, not the plaza underneath it. Restore the missing hay and armor.
SET @OGUID := 9100000;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID+12 AND `map`=1 AND `areaId`=5599 AND `id` IN (206579,206682,206684,206588,206591);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(@OGUID+0,206579,1,5034,5599,169,-10965,-1381,35.53,0,0,1,30,255,1),
(@OGUID+1,206682,1,5034,5599,169,-11025,-1397,10.81,1.44862,0.662619,0.748957,30,255,1),
(@OGUID+2,206684,1,5034,5599,169,-11025,-1397,10.81,1.44862,0.662619,0.748957,30,255,1),
(@OGUID+3,206682,1,5034,5599,169,-11135,-1382,10.81,1.44862,0.662619,0.748957,30,255,1),
(@OGUID+4,206684,1,5034,5599,169,-11135,-1382,10.81,1.44862,0.662619,0.748957,30,255,1),
(@OGUID+5,206682,1,5034,5599,169,-11144,-1430,10.81,1.44862,0.662619,0.748957,30,255,1),
(@OGUID+6,206684,1,5034,5599,169,-11144,-1430,10.81,1.44862,0.662619,0.748957,30,255,1),
(@OGUID+7,206588,1,5034,5599,169,-11122,-1433,10.81,0,0,1,60,255,1),
(@OGUID+8,206591,1,5034,5599,169,-11014,-1386,12.32,0,0,1,60,255,1),
(@OGUID+9,206588,1,5034,5599,169,-11009,-1362,12.16,0,0,1,60,255,1),
(@OGUID+10,206591,1,5034,5599,169,-11167,-1373,10.84,0,0,1,60,255,1),
(@OGUID+11,206588,1,5034,5599,169,-11160,-1398,10.81,0,0,1,60,255,1),
(@OGUID+12,206591,1,5034,5599,169,-11142,-1427,10.81,0,0,1,60,255,1);

-- Burn Hay targets the invisible activation object under the visible bale.
-- The goober supplies group quest credit. Reuse it after the 30-second fire.
UPDATE `gameobject_template` SET `Data1`=27923, `Data3`=30000 WHERE `entry`=206684;
UPDATE `gameobject_template_addon` SET `flags`=`flags`|16 WHERE `entry`=206684;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=88646 AND `SourceGroup` IN (1,2,3);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,3,88646,31,5,206684,'Burn Hay - target the bale for both the fire and the activation');
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_burn_hay','spell_uldum_adarrah_breakout');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(88646,'spell_uldum_burn_hay'),
(89328,'spell_uldum_adarrah_breakout');

UPDATE `creature_template` SET `ScriptName`='npc_uldum_neferset_jailer' WHERE `entry`=48029;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_adarrah_breakout' WHERE `entry`=48030;
UPDATE `creature_template` SET `VehicleId`=1203, `flags_extra`=`flags_extra`|128, `ScriptName`='npc_uldum_betrayal_camera' WHERE `entry`=47473;
UPDATE `creature_template` SET `VehicleId`=1203, `flags_extra`=`flags_extra`|128, `ScriptName`='npc_uldum_escape_camera' WHERE `entry`=47873;
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (47473,47873);
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES (47473,0,0,1,0),(47873,0,0,1,0);
UPDATE `quest_template_addon` SET `SourceSpellID`=89074 WHERE `ID`=28112;

-- Resolve the original broadcast lines through broadcast_text for localized clients.
DELETE FROM `creature_text` WHERE (`CreatureID` IN (48030,47912,47896,47112) AND `GroupID` BETWEEN 0 AND 3)
    OR (`CreatureID` IN (48028,47451) AND `GroupID` IN (0,1)) OR (`CreatureID` IN (48029,47098) AND `GroupID`=0);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,COALESCE(NULLIF(b.`Text`,''),b.`Text1`),12,100,b.`ID`,l.scene
FROM (
    SELECT 48030 npc,0 line,48271 msg,'Adarrah - pick lock' scene UNION ALL
    SELECT 48030,1,48272,'Adarrah - open cage' UNION ALL
    SELECT 48030,2,48273,'Adarrah - warn player' UNION ALL
    SELECT 48029,0,48101,'Jailer - escaped prisoner' UNION ALL
    SELECT 48028,0,48274,'Adarrah - jailer defeated' UNION ALL
    SELECT 48028,1,48275,'Adarrah - approach Nadun' UNION ALL
    SELECT 47451,0,47610,'Siamat - betrayal' UNION ALL
    SELECT 47451,1,47611,'Siamat - transformation' UNION ALL
    SELECT 47896,0,48118,'Nadun - free' UNION ALL
    SELECT 47896,1,48119,'Nadun - disguise' UNION ALL
    SELECT 47896,2,48123,'Nadun - escape' UNION ALL
    SELECT 47912,0,48114,'Adarrah - plan' UNION ALL
    SELECT 47912,1,48115,'Adarrah - plan' UNION ALL
    SELECT 47912,2,48116,'Adarrah - disguise' UNION ALL
    SELECT 47098,0,48120,'Budd - disguise' UNION ALL
    SELECT 47112,3,48122,'Adarrah - silence Budd'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;

-- Place each camera on the object that started the scene. The private copy
-- of the cage door uses its static counterpart as the placement target.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (88510,89074,89382) AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,88510,31,5,206579,'Betrayal Camera - Neferset Frond'),
(13,1,89074,31,3,46872,'Escape Camera - Prince Nadun'),
(13,1,89382,31,5,206953,'Breakout - cage');

-- The Imprisoned aura triggers the cage teleport and the quest credit. It
-- must be removed on abandon as well as on turning the quest in to Adarrah.
DELETE FROM `spell_area` WHERE `spell`=89318 AND `quest_start`=27003;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (89318,0,27003,10,2);
