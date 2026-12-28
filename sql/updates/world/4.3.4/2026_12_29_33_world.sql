-- Bad Datas. Only show the ready option on the active quest.
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=12441 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12441 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12441,0,9,28403,'Harrison Jones - Bad Datas in progress');
UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_at_crossroads' WHERE `entry`=48528;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_bad_datas' WHERE `entry`=48547;

-- Hide the stationary Harrison for his escort's owner.
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry`=48528;
DELETE FROM `spell_area` WHERE `spell`=90342 AND `area`=5672;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`aura_spell`,`flags`) VALUES
(90342,5672,28402,28403,66,9,-84473,3);

DELETE FROM `phase_area` WHERE `AreaId`=5672 AND `PhaseId`=353;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5672,353,'Chamber of the Moon - Fight');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=353 AND `SourceEntry`=5672;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,353,5672,47,28403,66,0,'Chamber - Bad Datas complete'),
(26,353,5672,8,28404,0,1,'Chamber - I''ll Do It By Hand not rewarded');

DELETE FROM `creature` WHERE `guid`=9100205 AND `id`=48558;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100205,48558,1,5034,5672,353,-8988.87,26.1875,-18.0337,0.31,60);

DELETE FROM `creature_text` WHERE (`CreatureID`=48547 AND `GroupID` BETWEEN 0 AND 5) OR (`CreatureID`=48554 AND `GroupID` IN (0,1));
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT IF(`ID` IN (48795,48807),48554,48547),
CASE `ID` WHEN 48791 THEN 0 WHEN 48792 THEN 1 WHEN 48793 THEN 2 WHEN 48804 THEN 3 WHEN 48805 THEN 4 WHEN 48806 THEN 5 WHEN 48795 THEN 0 WHEN 48807 THEN 1 END,
0,`Text`,12,100,`ID`,'Bad Datas' FROM `broadcast_text` WHERE `ID` IN (48791,48792,48793,48804,48805,48806,48795,48807);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=90384;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,90384,31,3,48528,'Summon Harrison - at the crossroads');
