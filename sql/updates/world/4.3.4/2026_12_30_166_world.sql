-- One keystone activates the dungeon buff for the entire instance.
UPDATE `quest_template_addon` SET `RequiredSkillPoints`=425 WHERE `ID` BETWEEN 28798 AND 28804 AND `RequiredSkillID`=794;
UPDATE `gameobject_template` SET `ScriptName`='go_dungeon_archaeology' WHERE `entry` BETWEEN 207406 AND 207412;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry` BETWEEN 28798 AND 28804 AND `ConditionTypeOrReference`=13 AND `ConditionValue1` BETWEEN 93073 AND 93080;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`)
SELECT 19, `ID`, 13, `RewardDisplaySpell`, 0, 0, CONCAT(`LogTitle`, ' - Shrine has not been activated in this instance')
FROM `quest_template` WHERE `ID` BETWEEN 28798 AND 28804;
