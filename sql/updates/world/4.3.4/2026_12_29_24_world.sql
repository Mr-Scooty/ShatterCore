-- Firing Squad. The walk can be replayed until Harrison accepts the quest.
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuId`=12403 AND `OptionID`=0;
UPDATE `conditions` SET `ConditionTypeOrReference`=47,`ConditionValue2`=10,`Comment`='Commander Schnottz - Require Firing Squad in quest log'
WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12403 AND `SourceEntry`=0 AND `ConditionValue1`=28267;
UPDATE `spell_area` SET `quest_end_status`=11 WHERE `spell`=89184 AND `quest_end`=28267 AND `area` IN (5602,5700);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_schnottz_firing_squad' WHERE `entry`=47972;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_firing_squad_camera',`VehicleId`=1176,`flags_extra`=`flags_extra`|128 WHERE `entry`=50408;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (50393,51097,51100);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_firing_squad' OR (`spell_id`=93996 AND `ScriptName`='spell_gen_clone');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(93984,'spell_uldum_firing_squad'),
(93996,'spell_gen_clone');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (94020,94021,94026);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,94020,31,3,50393,'Harrison''s Rope Beam 01 - Rope anchor'),
(13,1,94021,31,3,50393,'Harrison''s Rope Beam 02 - Rope anchor'),
(13,1,94026,31,3,51097,'Dust Explosion - Swing impact');

DELETE FROM `creature_text` WHERE `CreatureID` IN (49467,50630,50642,50652);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 49467,FIELD(`ID`,49484,49485,49486,49487,49491,49493,49494,49496,49495,49497,49498,49500,49501,49503)-1,
    0,`Text`,IF(`ID` IN (49491,49496,49503),14,12),100,`ID`,'Commander Schnottz - Firing Squad'
FROM `broadcast_text` WHERE `ID` IN (49484,49485,49486,49487,49491,49493,49494,49496,49495,49497,49498,49500,49501,49503);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT CASE `ID` WHEN 49488 THEN 50630 WHEN 49499 THEN 50642 ELSE 50652 END,0,0,`Text`,IF(`ID`=49488,12,14),100,`ID`,'Firing Squad'
FROM `broadcast_text` WHERE `ID` IN (49488,49499,49510);

-- Show the quest giver at the landing site until the player has
-- reported to him at the Oasis of Vir'sar.
DELETE FROM `creature` WHERE `id`=48162 AND `guid`=9100127;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100127,48162,1,5034,5602,325,-10517,983,43.961,1.56,60);
UPDATE `creature_template_addon` SET `auras`='84886' WHERE `entry`=48162;
DELETE FROM `spell_area` WHERE `spell`=94050 AND `area` IN (5602,5700);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(94050,5602,28267,28269,66,11,3),
(94050,5700,28267,28269,66,11,3);
