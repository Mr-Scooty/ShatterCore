-- Do the Honors. The item checks for focus 1690. Cover the approach
-- used by the cloned image and the central mechanism, not the quest giver.
DELETE FROM `gameobject` WHERE `guid` IN (9100051,9100052) AND `id`=206023;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100051,206023,1,5034,5431,169,-9224,-1553,-168,0,1,60,255,1),
(9100052,206023,1,5034,5431,169,-9258,-1553,-170,0,1,60,255,1);

UPDATE `creature_template` SET `VehicleId`=1176,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_orbs_camera' WHERE `entry`=46289;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_orbs_of_the_stars';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89314,'spell_uldum_orbs_of_the_stars');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (87397,89317,89360);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,87397,0,31,3,46195,'Star Power - Morning Star'),
(13,1,87397,1,31,3,46196,'Star Power - Evening Star'),
(13,1,87397,2,31,3,46197,'Star Power - Shooting Star'),
(13,1,87397,3,31,3,46198,'Star Power - North Star'),
(13,1,89317,0,31,3,46195,'Siphon Stars - Morning Star'),
(13,1,89317,1,31,3,46196,'Siphon Stars - Evening Star'),
(13,1,89317,2,31,3,46197,'Siphon Stars - Shooting Star'),
(13,1,89317,3,31,3,46198,'Siphon Stars - North Star'),
(13,1,89360,0,31,3,48034,'Summon Harrison - Target Harrison south of the obelisk');

-- Harrison runs off toward Ramkahen on turn-in.
DELETE FROM `creature` WHERE `guid`=9100071 AND `id`=48034;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100071,48034,1,5034,5423,169,-9427,-1516,67.6,3.02,60);
UPDATE `creature_template_addon` SET `auras`='84667' WHERE `entry`=48034;
DELETE FROM `spell_area` WHERE `spell`=89340 AND `area`=5423 AND `quest_start`=27669;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (89340,5423,27669,2,3);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_harrison_departure' WHERE `entry`=48045;
DELETE FROM `creature_text` WHERE `CreatureID`=48045 AND `GroupID`<4;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48045,`ID`-48278,0,`Text`,12,100,`ID`,'Do the Honors' FROM `broadcast_text` WHERE `ID` BETWEEN 48278 AND 48281;
