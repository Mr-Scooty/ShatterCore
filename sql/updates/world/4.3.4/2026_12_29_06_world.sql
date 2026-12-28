-- Khartut's Tomb. The three characters use the same positions as their
-- counterparts in the powder keg scene (84278, 84267 and 84268).
DELETE FROM `creature` WHERE `guid` BETWEEN 9100020 AND 9100029 AND `id` IN (44860,45140,45121,47326,45180);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100020,44860,1,5034,5455,169,-8951.19,-1545.78,94.45,3.73,60),
(9100021,45140,1,5034,5455,169,-8945.98,-1540.65,94.45,4.70,60),
(9100022,45121,1,5034,5455,169,-8953.91,-1539.6,94.45,3.73,60),
(9100023,47326,1,5034,5455,169,-8954,-1554,94.45,3.84,60),
(9100024,47326,1,5034,5455,169,-8949,-1550,94.45,0.74,60),
(9100025,47326,1,5034,5455,169,-8947,-1558,94.45,4.23,60),
(9100026,47326,1,5034,5455,169,-8958,-1540,94.45,5.68,60),
(9100027,47326,1,5034,5455,169,-8942,-1544,94.45,1.42,60),
(9100028,47326,1,5034,5455,169,-8961,-1556,94.45,2.91,60),
(9100029,45180,1,5034,5423,169,-9210,-1557,65.53,4.5,60);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_harrison_khartut' WHERE `entry`=44860;
UPDATE `creature_template_addon` SET `auras`='60921' WHERE `entry` IN (44860,45140,45121);
UPDATE `creature_template_addon` SET `auras`='60921 29266' WHERE `entry`=47326;
UPDATE `creature_template_addon` SET `auras`='84346' WHERE `entry`=45180;

-- The living pygmy appears during the landing. The corpse at the
-- obelisk is already in the database and offers Field Work.
DELETE FROM `creature` WHERE `guid`=284151 AND `id`=45181;
DELETE FROM `spell_area` WHERE (`area`=5455 AND `spell` IN (60922,49417) AND `quest_start` IN (28112,27141))
    OR (`area`=5423 AND `spell`=84347 AND `quest_start`=27141);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`,`flags`) VALUES
(60922,5455,28112,64,27141,9,3),
(49417,5455,27141,8,0,0,3),
(84347,5423,27141,66,27196,11,3);

DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 9100014 AND 9100019;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9100014 AND 9100019 AND `id` IN (205241,205390,205391,205242);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100014,205241,1,5034,5455,169,-8946.51,-1542.99,94.45,0,0,1,30,255,1),
(9100015,205390,1,5034,5455,169,-8957.08,-1546.62,94.59,5.98648,0.14780916,-0.98901590,30,255,1),
(9100016,205391,1,5034,5455,169,-8956.49,-1553.30,94.59,0.837758,0.40673664,0.91354549,30,255,1),
(9100017,205242,1,5034,5455,169,-8948,-1524,94.45,0,0,1,30,255,1),
(9100018,205242,1,5034,5455,169,-8949.4,-1524.88,94.45,0,0,1,30,255,1),
(9100019,205242,1,5034,5455,169,-8950.8,-1524,94.45,0,0,1,30,255,1);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES
(9100014,8,100),(9100015,9,100),(9100016,9,100),(9100017,9,100),(9100018,9,100),(9100019,9,100);

-- Premature Explosionation
UPDATE `creature_template` SET `VehicleId`=1082,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_powder_keg_camera' WHERE `entry`=45146;
UPDATE `creature_template` SET `VehicleId`=1084,`flags_extra`=`flags_extra`|128 WHERE `entry`=45161;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (45135,45160);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_powder_keg';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (84265,'spell_uldum_powder_keg');
DELETE FROM `creature_text` WHERE (`CreatureID`=45143 AND `GroupID` IN (0,1)) OR (`CreatureID`=45181 AND `GroupID`=0);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,l.chat,100,b.`ID`,'Premature Explosionation' FROM (
    SELECT 45143 npc,0 line,45284 msg,12 chat UNION ALL
    SELECT 45143,1,45286,14 UNION ALL
    SELECT 45181,0,45283,14
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
