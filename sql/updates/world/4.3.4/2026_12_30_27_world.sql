-- Anvilmar opens after Lockdown. Dwarven Outfitters (179) belongs to the old starting sequence.
UPDATE `quest_template_addon` SET `PrevQuestID`=24473 WHERE `ID` IN (3106,3107,3108,3109,3110,3115,24494,24496);
UPDATE `quest_template` SET `RewardNextQuest`=24530 WHERE `ID`=3108;
UPDATE `quest_template` SET `RewardNextQuest`=26904 WHERE `ID`=3115;
UPDATE `quest_template_addon` SET `PrevQuestID`=3108 WHERE `ID`=24530;
UPDATE `quest_template_addon` SET `PrevQuestID`=3115 WHERE `ID`=26904;

-- The level 3 practice quests are side trips back to the instructor introduced by Nevin.
UPDATE `quest_template_addon` SET `PrevQuestID`=CASE `ID`
    WHEN 26198 THEN 26197 WHEN 26200 THEN 26199 WHEN 26201 THEN 26202
    WHEN 26204 THEN 26203 WHEN 26207 THEN 26206 END
WHERE `ID` IN (26198,26200,26201,26204,26207);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=26208 AND `ConditionTypeOrReference`=8 AND `ConditionValue1` BETWEEN 26421 AND 26425;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(19,0,26208,0,8,0,26421,0,0,'The Fight Continues follows Meet the High Tinker (26421)'),
(19,0,26208,1,8,0,26422,0,0,'The Fight Continues follows Meet the High Tinker (26422)'),
(19,0,26208,2,8,0,26423,0,0,'The Fight Continues follows Meet the High Tinker (26423)'),
(19,0,26208,3,8,0,26424,0,0,'The Fight Continues follows Meet the High Tinker (26424)'),
(19,0,26208,4,8,0,26425,0,0,'The Fight Continues follows Meet the High Tinker (26425)');

-- The same Flash Heal exercise is used on both sides of the mountain.
UPDATE `creature_template` SET `ScriptName`='npc_wounded_milita', `RegenHealth`=0 WHERE `entry` IN (42501,44405);

-- Limit Sten's kit to the wounded soldiers. The spell grants credit to the caster.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=69855 AND `ConditionTypeOrReference`=31;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(17,0,69855,0,31,1,3,37080,0,'Heal Wounded Mountaineer requires a Wounded Coldridge Mountaineer');

-- Restore Milo and the gyro on re-entry, including the trip back with the supplies.
DELETE FROM `spell_area` WHERE `spell`=70044 AND `area` IN (132,800) AND `quest_start`=24491;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(70044,132,24491,24492,3,74,11),
(70044,800,24491,24492,3,74,11);
