-- Prince Nadun stands by the entrance to the Ramkahen palace during the
-- vote quests. His incarnation at the Arsad Trade Post remains independent.
SET @CGUID := 9100010;
DELETE FROM `creature` WHERE `guid`=@CGUID AND `id`=47959;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(@CGUID,47959,1,5034,5466,169,-9433.10,-964.90,111.01,2.21,60);
UPDATE `creature_template_addon` SET `auras`='60921' WHERE `entry`=47959;
DELETE FROM `spell_area` WHERE `area`=5466 AND `spell`=60922 AND `quest_start`=27628;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`,`flags`) VALUES
(60922,5466,27628,64,28533,11,3);

-- Send Word to Phaoris. The post-Orsis scene uses the same passenger
-- phase as the escape from the Lost City.
UPDATE `creature_template` SET `VehicleId`=1203, `flags_extra`=`flags_extra`|128, `ScriptName`='npc_uldum_post_orsis_camera' WHERE `entry`=48991;
DELETE FROM `creature_template_movement` WHERE `CreatureId`=48991;
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES (48991,0,0,1,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=91377 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,91377,31,3,47684,'Post-Orsis camera - King Phaoris');

DELETE FROM `creature_text` WHERE `CreatureID` IN (48978,48987) AND `GroupID` BETWEEN 0 AND 2;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,12,100,b.`ID`,l.scene
FROM (
    SELECT 48978 npc,0 line,49079 msg,'Phaoris - avert war' scene UNION ALL
    SELECT 48987,0,49085,'Nadun - reconsider' UNION ALL
    SELECT 48978,1,49081,'Phaoris - fate of Orsis' UNION ALL
    SELECT 48987,1,49086,'Nadun - legacy' UNION ALL
    SELECT 48978,2,49082,'Phaoris - High Council vote' UNION ALL
    SELECT 48987,2,49087,'Nadun - call for haste'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
