-- Meet Me In Vir'sar. Harrison leaves the crane on acceptance. Keep
-- the landing version available if the player abandons on the way.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_harrison_rescue' WHERE `entry`=48162;
UPDATE `spell_area` SET `quest_end_status`=1 WHERE `spell`=94050 AND `quest_end`=28269 AND `area` IN (5602,5700);
DELETE FROM `creature_text` WHERE `CreatureID`=48167 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48167,0,0,`Text`,12,100,`ID`,'Harrison Jones - Meet Me In Vir''sar' FROM `broadcast_text` WHERE `ID`=48281;

-- Friend of a Friend. The original Sullah and wagon already have
-- invisibility 6. Use the matching detection spells for the Oasis.
DELETE FROM `creature` WHERE `id`=48186 AND `guid`=9100128;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100128,48186,1,5034,5670,169,-8341,767,152.59,1.94,60);
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry`=48186;
DELETE FROM `creature_addon` WHERE `guid`=264218;
INSERT INTO `creature_addon` (`guid`,`auras`) VALUES (264218,'82358');
DELETE FROM `spell_area` WHERE `spell` IN (89559,89969) AND `area`=5670;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(89559,5670,28269,28402,66,11,3),
(89969,5670,28273,28274,66,9,3);
