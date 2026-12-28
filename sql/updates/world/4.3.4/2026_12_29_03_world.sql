-- Gnomebliteration. The stationary core offers a retry after an early
-- exit. The moving core has the original Fusion Speed action (87094).
UPDATE `creature_template` SET `ScriptName`='npc_uldum_fusion_core' WHERE `entry`=46750;
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=12578 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12578 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12578,0,9,27779,'Fusion Core - retry Gnomebliteration');

UPDATE `creature_template` SET `VehicleId`=1187,`unit_flags`=`unit_flags`|2,`unit_flags2`=`unit_flags2`|64,
    `speed_run`=3.57143,`ScriptName`='npc_uldum_rolling_core' WHERE `entry`=46372;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_crazed_gnome' WHERE `entry` IN (46384,46568);
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_fusion_core_ride','spell_uldum_fusion_core','spell_uldum_fusion_core_trample');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(94696,'spell_uldum_fusion_core_ride'),(86419,'spell_uldum_fusion_core'),(86422,'spell_uldum_fusion_core_trample');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND ((`SourceEntry`=86419 AND `SourceGroup`=3) OR (`SourceEntry`=86422 AND `SourceGroup`=1));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,3,86419,0,31,3,46384,'Fusion Core - Crazed Gnome'),
(13,3,86419,1,31,3,46568,'Fusion Core - Crazed Spiderbot Pilot'),
(13,1,86422,0,31,3,46372,'Fusion Core Trample - Fusion Core');
DELETE FROM `creature_text` WHERE `CreatureID`=46372 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 46372,0,0,`Text`,42,100,`ID`,'Fusion Core - return to eastern Uldum' FROM `broadcast_text` WHERE `ID`=50641;
