-- Neferset Prison. The chained Ramkahen prisoner is the objective at
-- 71.3, 73.7. The captive fights in place with his existing two abilities.
SET @CGUID := 9100011;
DELETE FROM `creature` WHERE `guid`=@CGUID AND `id`=46425;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(@CGUID,46425,1,5034,5717,169,-11072,-1972,9.71,2.35,15);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=46425 AND `id` IN (0,1);
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_ramkahen_prisoner' WHERE `entry`=46425;
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=12121 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12121 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12121,0,9,27707,'Ramkahen Prisoner - Neferset Prison');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=86544 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,1,86544,31,4,'Ramkahen Prisoner Credit - nearby players');
DELETE FROM `creature_text` WHERE `CreatureID`=46425 AND `GroupID` BETWEEN 0 AND 3;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 46425,l.line,0,b.`Text`,l.chat,100,b.`ID`,l.scene FROM (
    SELECT 0 line,46520 msg,12 chat,'Ramkahen Prisoner - guards' scene UNION ALL
    SELECT 1,46524,16,'Ramkahen Prisoner - key' UNION ALL
    SELECT 2,46521,12,'Ramkahen Prisoner - freed' UNION ALL
    SELECT 3,46522,12,'Ramkahen Prisoner - warn of Caimas'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
