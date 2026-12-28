-- See You on the Other Side! Follow the column up Maker's Ascent.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_at_gun' WHERE `entry`=48698;
UPDATE `creature_template` SET `VehicleId`=1374,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_makers_ascent' WHERE `entry`=49109;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (49113,49127);
DELETE FROM `spell_target_position` WHERE `ID` IN (91569,91598) AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`) VALUES
(91569,0,1,-8571.7,85.3,277.88,3.54302),
(91598,0,1,-8679,201,338.3,2.19);

-- Show the aftermath only while the sight follows the runners.
DELETE FROM `phase_area` WHERE `AreaId` IN (5674,5671) AND `PhaseId`=356;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5674,356,'Maker''s Ascent - After the bombardment'),
(5671,356,'Temple of Uldum - After the bombardment');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=356 AND `SourceEntry` IN (5674,5671);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,356,5674,1,84683,1,'Maker''s Ascent - On board the camera'),
(26,356,5674,47,28613,2,'Maker''s Ascent - See You on the Other Side!'),
(26,356,5671,1,84683,1,'Temple of Uldum - On board the camera'),
(26,356,5671,47,28613,2,'Temple of Uldum - See You on the Other Side!');

DELETE FROM `creature` WHERE `guid`=9100213 AND `id`=47158;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100213,47158,1,5034,5671,169,-8681,204,338.89,5.30,60);
UPDATE `creature_template_addon` SET `auras`='84753' WHERE `entry`=47158;
DELETE FROM `spell_area` WHERE `spell`=91639 AND `area`=5671;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(91639,5671,28613,27748,66,9,3);
-- Fortune and Glory raises a barrier at each end of the arena only
-- during the fight. Remove the six overlapping pairs left by the event.
DELETE FROM `gameobject` WHERE `id`=206544 AND `guid` IN
(201772,201773,202327,202328,202519,202524,202579,202584,212354,212355,218680,218681);
