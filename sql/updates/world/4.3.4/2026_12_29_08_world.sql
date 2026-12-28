-- The Thrill of Discovery. Either wall on a given side counts.
-- The upper volume (6285) belongs to the removed ceiling objective.
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (6284,6286,6287,6288,6289);
INSERT INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES
(6284,'at_uldum_chamber_of_the_stars'),
(6286,'at_uldum_chamber_of_the_stars'),
(6287,'at_uldum_chamber_of_the_stars'),
(6288,'at_uldum_chamber_of_the_stars'),
(6289,'at_uldum_chamber_of_the_stars');

-- Lessons From the Past
UPDATE `creature_template` SET `ScriptName`='npc_uldum_schnottz_scout' WHERE `entry`=45874;
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=12058 AND `OptionID` IN (0,1);
DELETE FROM `spell_area` WHERE `spell`=85548 AND `area`=5431;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`,`flags`) VALUES
(85548,5431,27196,64,27541,11,3);

-- The skeleton or its rope can start Be Prepared during exploration.
-- Harrison offers a fallback after the scout's errand. Both versions
-- provide the first regular piece of rope and require five more.
UPDATE `quest_template_addon` SET `PrevQuestID`=27196 WHERE `ID`=27517;
UPDATE `creature_loot_template` SET `Chance`=100,`QuestRequired`=1 WHERE `Entry`=45765 AND `Item`=61321;
UPDATE `creature_loot_template` SET `Chance`=100 WHERE `Entry`=45765 AND `Item`=61322;
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=12058 AND `SourceEntry` IN (0,1))
    OR (`SourceTypeOrReferenceId`=1 AND `SourceGroup`=45765 AND `SourceEntry`=61322)
    OR (`SourceTypeOrReferenceId`=19 AND `SourceEntry`=27517 AND `ConditionValue1`=27511)
    OR (`SourceTypeOrReferenceId`=19 AND `SourceEntry`=28602 AND `ConditionValue1`=27541);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(15,12058,0,47,27541,10,0,0,'Scout journal - Lessons From the Past in log'),
(15,12058,0,2,61930,1,1,1,'Scout journal - Not already taken'),
(15,12058,1,9,27541,0,0,0,'Spectacles - Lessons From the Past in progress'),
(15,12058,1,2,61929,1,1,1,'Spectacles - Not already taken'),
(19,0,27517,47,27511,74,0,0,'Be Prepared - Started exploring the chamber'),
(19,0,28602,8,27541,0,0,0,'Be Prepared - Harrison offers the alternative after Lessons From the Past'),
(1,45765,61322,47,27511,74,0,0,'Piece of Rope - Started exploring the chamber'),
(1,45765,61322,14,27517,0,0,0,'Piece of Rope - Not on the skeleton version'),
(1,45765,61322,14,28602,0,0,0,'Piece of Rope - Not on the Harrison version'),
(1,45765,61322,2,61322,1,1,1,'Piece of Rope - Only one quest starter');
