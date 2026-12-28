-- Make Yourself Useful. The original linked spells on the uniform
-- supply the disguise, detection and neutral reaction to the workers.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12238 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12238,0,9,27969,'Slacking Laborer - Require Make Yourself Useful in progress'),
(15,12238,0,1,88210,'Slacking Laborer - Must be wearing a trooper uniform');
DELETE FROM `spell_area` WHERE `spell`=88210 AND `area` IN (5602,5700);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(88210,5602,27969,10,2),(88210,5700,27969,10,2);
UPDATE `npc_text` SET `BroadcastTextID1`=47445 WHERE `ID`=17189 AND `BroadcastTextID1`=47449 AND `BroadcastTextID5`=47449;

UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_slacking_laborer' WHERE `entry`=47292;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=47292 AND `id`=0 AND `action_param1`=14890;
UPDATE `creature_text` SET `GroupID`=1,`ID`=`ID`-4 WHERE `CreatureID`=47292 AND `GroupID`=0 AND `ID` BETWEEN 4 AND 8;
