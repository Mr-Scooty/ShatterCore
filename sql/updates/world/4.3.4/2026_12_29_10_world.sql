-- Tipping the Balance
UPDATE `creature_template` SET `ScriptName`='npc_uldum_harrison_chamber' WHERE `entry`=45296;
UPDATE `creature_template` SET `VehicleId`=1143,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_tipping_camera' WHERE `entry`=45737;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (45722,45742,45686);
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=12037 AND `OptionID`=0;
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=12037 AND `SourceEntry`=0)
    OR (`SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (85051,85316,85323));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(15,12037,0,9,27431,0,'What can I do to help? - Tipping the Balance in progress'),
(13,1,85051,31,3,45722,'Harrison rope - Hand'),
(13,1,85316,31,3,45742,'Harrison rope - Chest'),
(13,1,85323,31,3,45722,'Harrison rope - Swing from hand');
DELETE FROM `creature_text` WHERE `CreatureID`=45505 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 45505,0,0,`Text`,12,100,`ID`,'Tipping the Balance' FROM `broadcast_text` WHERE `ID`=45686;

-- The heads and the scarabs become visible as the camera lets go.
DELETE FROM `spell_area` WHERE `area`=5431 AND `spell` IN (85945,85967) AND `quest_start`=27431;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(85945,5431,27431,66,3),
(85967,5431,27431,66,3);
DELETE FROM `gameobject_addon` WHERE `guid`=205954;
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (205954,18,100);
