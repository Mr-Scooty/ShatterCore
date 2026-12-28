-- Missed Me By Zhat Much! Two quest invisibility channels let players
-- escort Schnottz independently and see him at the correct destination.
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuId`=12354 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (12354,12403) AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12354,0,9,28187,'Commander Schnottz - Require Missed Me By Zhat Much! in progress'),
(15,12403,0,9,28267,'Commander Schnottz - Require Firing Squad in progress');
UPDATE `creature_template` SET `ScriptName`='npc_uldum_burning_command_post' WHERE `entry`=47940;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_schnottz_escort',`unit_flags`=`unit_flags`|768 WHERE `entry`=47957;
UPDATE `creature_template_addon` SET `auras`='89186' WHERE `entry`=47957;
UPDATE `creature_template_addon` SET `auras`='83080' WHERE `entry` IN (47945,47946,47972);
DELETE FROM `spell_area` WHERE `spell`=89184 AND `area` IN (5602,5700);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(89184,5602,28187,28267,66,9,3),
(89184,5700,28187,28267,66,9,3);
DELETE FROM `creature` WHERE `guid` BETWEEN 9100114 AND 9100116 AND `id` IN (47972,47945,47946);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100114,47972,1,5034,5602,325,-10638,1047,25.965,2.5855,60),
(9100115,47945,1,5034,5602,325,-10634,1044,25.798,2.3851,60),
(9100116,47946,1,5034,5602,325,-10634,1051,26.009,3.4356,60);
DELETE FROM `creature_text` WHERE `CreatureID`=47957;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 47957,`ID`-48156,0,`Text`,12,100,`ID`,'Commander Schnottz - Missed Me By Zhat Much!'
FROM `broadcast_text` WHERE `ID` BETWEEN 48156 AND 48162;
