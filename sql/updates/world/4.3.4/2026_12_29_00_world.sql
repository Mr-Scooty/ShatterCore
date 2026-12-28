-- Legion Outpost drill at Salhet's quest marker
DELETE FROM `creature` WHERE `guid` BETWEEN 9100013 AND 9100018 AND `id` IN (46334,46335);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100013,46335,1,5034,5500,169,1,-9976,-1249,42.30,3.14,60),
(9100014,46334,1,5034,5500,169,1,-9984,-1255,42.32,0,60),
(9100015,46334,1,5034,5500,169,1,-9984,-1243,42.08,0,60),
(9100016,46334,1,5034,5500,169,1,-9990,-1255,41.94,0,60),
(9100017,46334,1,5034,5500,169,1,-9990,-1249,42.06,0,60),
(9100018,46334,1,5034,5500,169,1,-9990,-1243,42.04,0,60);
UPDATE `creature` SET `orientation`=0,`equipment_id`=1 WHERE `guid`=9100012 AND `id`=46883;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_legion_sergeant' WHERE `entry`=46335;
DELETE FROM `creature_text` WHERE (`CreatureID`=46335 AND `GroupID` BETWEEN 0 AND 2) OR (`CreatureID`=46883 AND `GroupID`=0);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 46335,FIELD(`ID`,46395,46396,46394)-1,0,`Text`,14,100,`ID`,'Ramkahen Sergeant - drill' FROM `broadcast_text` WHERE `ID` BETWEEN 46394 AND 46396
UNION ALL
SELECT 46883,0,`ID`-46929,`Text`,12,100,`ID`,'Salhet - drill' FROM `broadcast_text` WHERE `ID` BETWEEN 46929 AND 46932;

-- The High Council's Decision plays when the king receives the quest.
UPDATE `creature_template` SET `VehicleId`=1203,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_high_council_camera' WHERE `entry`=49167;
DELETE FROM `creature_template_movement` WHERE `CreatureId`=49167;
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES (49167,0,0,1,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=91628 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,91628,31,3,47684,'High Council camera - King Phaoris');

DELETE FROM `creature_text` WHERE `CreatureID` IN (49170,49172,49183,49175,49202) AND `GroupID` BETWEEN 0 AND 3;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,12,100,b.`ID`,l.scene FROM (
    SELECT 49170 npc,0 line,49257 msg,'Phaoris - council' scene UNION ALL
    SELECT 49183,0,49260,'Kamses - vote' UNION ALL
    SELECT 49175,0,49261,'Tanotep - vote' UNION ALL
    SELECT 49172,0,49262,'Amet - abstain' UNION ALL
    SELECT 49172,1,49264,'Amet - peace' UNION ALL
    SELECT 49172,2,49282,'Amet - war' UNION ALL
    SELECT 49172,3,49265,'Amet - hope' UNION ALL
    SELECT 49202,0,49284,'Envoy - border' UNION ALL
    SELECT 49202,1,49285,'Envoy - injury' UNION ALL
    SELECT 49170,1,49288,'Phaoris - Nadun' UNION ALL
    SELECT 49170,2,49287,'Phaoris - regiments' UNION ALL
    SELECT 49170,3,49286,'Phaoris - decision'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
