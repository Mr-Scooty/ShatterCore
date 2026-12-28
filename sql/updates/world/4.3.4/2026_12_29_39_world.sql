-- Fortune and Glory. The conversation, the pursuit and the battle
-- share one Colossus in the temple courtyard.
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1,`OptionBroadcastTextID`=47369 WHERE `MenuID`=12231 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12231 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12231,0,9,27748,'Harrison Jones - Fortune and Glory in progress');
UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_at_temple' WHERE `entry`=47158;
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_obsidian_colossus' WHERE `entry`=46646;
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_schnottz_rifleman' WHERE `entry`=47067;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (46646,47067);
UPDATE `creature` SET `spawntimesecs`=30 WHERE `guid`=290103 AND `id`=46646;

-- These vehicles and their passengers only appear during the event.
DELETE FROM `creature` WHERE (`guid` IN (265175,265177) AND `id`=47222) OR (`guid` IN (265176,265178) AND `id`=47221)
 OR (`guid`=265161 AND `id`=47223) OR (`guid`=265160 AND `id`=47224);

-- The Harrison on the upper landing takes over after the fight.
DELETE FROM `creature` WHERE `guid`=9100214 AND `id`=49151;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100214,49151,1,5034,5671,169,-8841,377,353.57,5.30,60);
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry`=49151;
DELETE FROM `spell_area` WHERE `spell`=91416 AND `area`=5671;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(91416,5671,27748,28612,66,1,3);

DELETE FROM `creature_text` WHERE (`CreatureID` IN (46798,47160) AND `GroupID` BETWEEN 0 AND 4)
 OR (`CreatureID`=47067 AND `GroupID`=0) OR (`CreatureID`=46646 AND `GroupID` BETWEEN 0 AND 2);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT CASE WHEN `ID` IN (47193,47194,47263,47236,47264) THEN 46798 WHEN `ID` IN (47219,47245,47265,47266,47360) THEN 47160
 WHEN `ID`=47235 THEN 47067 ELSE 46646 END,
CASE WHEN `ID` IN (47193,47219,47235,47270) THEN 0 WHEN `ID` IN (47194,47245,47372) THEN 1 WHEN `ID` IN (47263,47265,47357) THEN 2
 WHEN `ID` IN (47236,47266) THEN 3 ELSE 4 END,0,`Text`,
CASE WHEN `ID` IN (47235,47360) THEN 14 WHEN `ID` IN (47270,47357,47372) THEN 41 ELSE 12 END,
100,`ID`,'Fortune and Glory' FROM `broadcast_text` WHERE `ID` IN
(47193,47194,47263,47236,47264,47219,47245,47265,47266,47360,47235,47270,47372,47357);

-- Scale level 85 weapons for the courtyard. The riflemen use their
-- actual weapon damage for both Shoot and Bomb.
UPDATE `creature_template` SET `DamageModifier`=9 WHERE `entry`=47067;
UPDATE `creature_template` SET `DamageModifier`=5 WHERE `entry`=46646;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_sweeping_attack','spell_uldum_sweeping_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(87680,'spell_uldum_sweeping_attack'),
(88102,'spell_uldum_sweeping_damage');
