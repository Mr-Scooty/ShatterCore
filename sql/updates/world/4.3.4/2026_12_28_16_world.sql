-- The Weakest Link. Salhet at the Legion Outpost and his companion on
-- Sunwatcher's Ridge are different quest givers.
DELETE FROM `creature` WHERE `guid`=9100012 AND `id`=46883;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100012,46883,1,5034,5500,169,-9984,-1248,41.86,0.68,60);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_salhet' WHERE `entry`=48022;

-- Keep him available for Salhet's Secret, even after an abandon or a
-- return to the ridge after turning in Shaping Up.
DELETE FROM `spell_area` WHERE `spell`=89298;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`) VALUES
(89298,5665,28210,28276,74,1);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_salhet';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89298,'spell_uldum_salhet');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=89312;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,89312,31,3,48022,'Salhet Periodic Aura - Salhet on Sunwatcher''s Ridge');
DELETE FROM `creature_text` WHERE `CreatureID`=48022 AND `GroupID` IN (0,1);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48022,IF(`ID`=48265,0,1),0,`Text`,12,100,`ID`,'Salhet - Shaping Up' FROM `broadcast_text` WHERE `ID` IN (48263,48265);
