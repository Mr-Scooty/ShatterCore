-- I'll Do It By Hand. The reward spell starts the beam sequence.
DELETE FROM `spell_script_names` WHERE `spell_id`=94237 AND `ScriptName`='spell_uldum_activate_the_moon';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (94237,'spell_uldum_activate_the_moon');
UPDATE `creature_template` SET `ScriptName`='npc_uldum_moon_activation',`VehicleId`=1528,`flags_extra`=`flags_extra`|128 WHERE `entry`=50404;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry`=51144;
UPDATE `creature` SET `PhaseId`=388 WHERE `guid`=265895 AND `id`=48606;

-- The conference is at the surface opening, just beyond the obelisk.
DELETE FROM `phase_area` WHERE `AreaId` IN (5668,5672) AND `PhaseId`=354;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5672,354,'Chamber of the Moon - Final'),
(5668,354,'Chamber of the Moon - Meet Sullah');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=354 AND `SourceEntry` IN (5668,5672);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(26,354,5672,8,28404,0,'Chamber active after I''ll Do It By Hand'),
(26,354,5668,8,28404,0,'Sullah and Harrison after I''ll Do It By Hand'),
(26,354,5668,8,28482,1,'Sullah and Harrison before the artillery');
DELETE FROM `creature` WHERE `guid` BETWEEN 9100206 AND 9100207 AND `id` IN (48604,48621);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100206,48621,1,5034,5668,354,-9099,-170,142.50,0.73,60),
(9100207,48604,1,5034,5668,354,-9095,-168,142.50,3.05,60);

-- Only the adventurer taking Sullah's Gift sees Harrison set out.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_sullah_at_obelisk' WHERE `entry`=48621;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_to_precipice' WHERE `entry`=48703;
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry`=48604;
DELETE FROM `spell_area` WHERE `spell`=90528 AND `area`=5668;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(90528,5668,28404,28482,64,1,3);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=90727;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,90727,31,3,48604,'Sullah''s Gift - Summon at Harrison Jones');
DELETE FROM `creature_text` WHERE `CreatureID`=48703 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48703,0,0,`Text`,12,100,`ID`,'Harrison Jones - Sullah''s Gift' FROM `broadcast_text` WHERE `ID`=48872;
