-- Doing it the Hard Way. Keep the third-floor Brann separate from
-- the Vault of Lights event on the first floor.
UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`ScriptName`='npc_hoo_brann_repository' WHERE `entry`=49941;
UPDATE `creature_template` SET `VehicleId`=1417,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_hoo_reorigination_camera' WHERE `entry`=50391;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128,`ScriptName`='npc_hoo_reorigination_device' WHERE `entry`=50416;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (92911,93476);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,92911,31,3,49941,'Ping Brann - Brann at the repository'),
(13,1,93476,31,3,50416,'Invisible Beam - Halls of Origination Beam Bunny');

DELETE FROM `creature_text` WHERE (`CreatureID`=49941 AND `GroupID` BETWEEN 0 AND 13) OR (`CreatureID`=49951 AND `GroupID` BETWEEN 0 AND 5);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 49941,CASE `ID`
    WHEN 49790 THEN 0 WHEN 49795 THEN 1 WHEN 49791 THEN 2 WHEN 49797 THEN 3
    WHEN 49799 THEN 4 WHEN 49800 THEN 5 WHEN 49802 THEN 6 WHEN 49803 THEN 7
    WHEN 49817 THEN 8 WHEN 49818 THEN 9 WHEN 49819 THEN 10 WHEN 49805 THEN 11
    WHEN 49822 THEN 12 WHEN 49823 THEN 13 END,
    0,`Text`,12,100,`ID`,'Brann Bronzebeard - Doing it the Hard Way'
FROM `broadcast_text` WHERE `ID` IN (49790,49795,49791,49797,49799,49800,49802,49803,49817,49818,49819,49805,49822,49823)
UNION ALL
SELECT 49951,CASE `ID` WHEN 49792 THEN 0 WHEN 49794 THEN 1 WHEN 49796 THEN 2 WHEN 49798 THEN 3 WHEN 49801 THEN 4 WHEN 49820 THEN 5 END,
    0,`Text`,41,100,`ID`,'Repository Guardian - Doing it the Hard Way'
FROM `broadcast_text` WHERE `ID` IN (49792,49794,49796,49798,49801,49820);

DELETE FROM `npc_text` WHERE `ID`=9100125 AND `BroadcastTextID0`=49836;
INSERT INTO `npc_text` (`ID`,`text0_0`,`BroadcastTextID0`,`Probability0`)
SELECT 9100125,`Text`,`ID`,1 FROM `broadcast_text` WHERE `ID`=49836;
DELETE FROM `gossip_menu` WHERE `MenuID`=12518 AND `TextID`=9100125;
INSERT INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (12518,9100125);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=14 AND `SourceGroup`=12518 AND `SourceEntry` IN (17606,9100125);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(14,12518,17606,8,28753,1,'Brann - Before Doing it the Hard Way reward'),
(14,12518,9100125,8,28753,0,'Brann - After Doing it the Hard Way reward');
