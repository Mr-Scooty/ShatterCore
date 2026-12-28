-- Tailgunner! Initialize on accept. Harrison can start the sequence
-- again for a player who disconnected or left the turret early.
UPDATE `quest_template_addon` SET `SourceSpellID`=87664 WHERE `ID`=27905;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=12170 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionIcon`,`OptionText`,`OptionBroadcastTextID`,`OptionType`,`OptionNpcFlag`)
SELECT 12170,0,0,`Text`,`ID`,1,1 FROM `broadcast_text` WHERE `ID`=21971;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12170 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12170,0,9,27905,'Harrison Jones - Resume Tailgunner');

UPDATE `creature_template` SET `VehicleId`=1234,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_tailgunner_camera' WHERE `entry`=47055;
UPDATE `creature_template` SET `VehicleId`=1235,`RegenHealth`=0,`ScriptName`='npc_uldum_escape_bomber' WHERE `entry`=47054;
UPDATE `creature_template` SET `VehicleId`=1243,`ScriptName`='npc_uldum_tailgun' WHERE `entry`=47102;
UPDATE `creature_template` SET `AIName`='PassiveAI' WHERE `entry` IN (47049,47050,47051,47052,47074,47075,47083,47089,47092);
UPDATE `creature_template` SET `AIName`='',`RegenHealth`=0,`ScriptName`='npc_uldum_schnottz_fighter' WHERE `entry`=47562;
DELETE FROM `vehicle_seat_addon` WHERE `SeatEntry` IN (8898,8901);
INSERT INTO `vehicle_seat_addon` (`SeatEntry`,`SeatOffsetO`) VALUES (8898,3.14159),(8901,3.14159);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_tailgunner_initialize','spell_uldum_tailgun_targeting');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(87664,'spell_uldum_tailgunner_initialize'),
(88650,'spell_uldum_tailgun_targeting'),
(88669,'spell_uldum_tailgun_targeting'),
(88698,'spell_uldum_tailgun_targeting');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (87671,88650,88669,88698);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,87671,31,3,47049,'Mirror Image Aura - Cloned Image'),
(13,1,88650,31,3,47562,'Homing Missile - Schnottz Fighter'),
(13,1,88669,31,3,47054,'Anti-Air Rocket - Schnottz Bomber'),
(13,1,88698,31,3,47562,'Machine Gun Impact - Schnottz Fighter');
DELETE FROM `creature_text` WHERE `CreatureID` IN (47050,47074) AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT IF(`ID`=47096,47050,47074),0,0,`Text`,IF(`ID`=47096,12,14),100,`ID`,'Tailgunner' FROM `broadcast_text` WHERE `ID` IN (47096,47104);

-- Vir'naal Dam
DELETE FROM `creature` WHERE `guid`=9100074 AND `id`=48082;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100074,48082,1,5034,5666,169,-9749,-974,106.76,3.927,60);
UPDATE `creature_template_addon` SET `auras`='60921' WHERE `entry`=48082;
DELETE FROM `spell_area` WHERE `spell`=60922 AND `area`=5666 AND `quest_start`=27905;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (60922,5666,27905,2,3);
