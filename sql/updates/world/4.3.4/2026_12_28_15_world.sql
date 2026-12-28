-- Ploughshares to Swords. Only available laborers answer recruiters.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=46333 AND `id` IN (0,1);
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_ramkahen_laborer' WHERE `entry`=46333;
DELETE FROM `creature_text` WHERE `CreatureID`=46333 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 46333,0,`ID`-48229,`Text`,12,100,`ID`,'Ramkahen Laborer - recruited' FROM `broadcast_text` WHERE `ID` BETWEEN 48229 AND 48234;

-- Ancient Weapons. The existing spell focus limits use to the smugglers' camp.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_horn_of_ramkahen';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (87298,'spell_uldum_horn_of_ramkahen');

-- Extend the focus to the northern approach so the horn can be sounded
-- before the first smuggler attacks. Spell focus radius 50 covers 25 yd.
DELETE FROM `gameobject` WHERE `guid`=9100013 AND `id`=207710;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100013,207710,1,5034,5715,169,-10419,-1306,44,0,1,300,255,1);
