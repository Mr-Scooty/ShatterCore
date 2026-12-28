-- Master Trapper. The quest item list also names these three Uldum beasts.
UPDATE `creature_loot_template` SET `QuestRequired`=1 WHERE `Item`=63541 AND `Entry` IN (45321,47202,47720,47726,47803,48239,51193,51675);
DELETE FROM `creature_loot_template` WHERE `Item`=63541 AND `Entry` IN (45202,45859,46317);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`Comment`) VALUES
(45202,63541,100,1,'Mangy Hyena - Meat Scrap'),
(45859,63541,100,1,'Venomblood Scorpid - Meat Scrap'),
(46317,63541,100,1,'Neferset Crocolisk - Meat Scrap');

-- The AI extends SmartAI so the pygmies retain their combat abilities.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_trapping_target' WHERE `entry` IN (51193,51217);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_captured_camel' WHERE `entry` IN (51194,51197,51198);
DELETE FROM `creature_text` WHERE `CreatureID` IN (51193,51217) AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT IF(`ID`=50643,51193,51217),0,0,`Text`,42,100,`ID`,'Sullah - target weakened'
FROM `broadcast_text` WHERE `ID` IN (50643,49489);
DELETE FROM `spell_script_names` WHERE `spell_id` IN (93753,94428) AND `ScriptName`='spell_uldum_sullah_capture';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(93753,'spell_uldum_sullah_capture'),
(94428,'spell_uldum_sullah_capture');

-- Jonesy Sent For You is a breadcrumb after ANY of Sullah's three jobs.
-- Harrison also accepts direct visits after Two Tents.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=0 WHERE `ID` IN (28350,28351,28352);
UPDATE `quest_template_addon` SET `PrevQuestID`=28274 WHERE `ID`=28353;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=28353 AND `ConditionTypeOrReference`=8 AND `ConditionValue1` IN (28350,28351,28352);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,28353,0,8,28350,'Jonesy Sent For You after Master Trapper'),
(19,28353,1,8,28351,'Jonesy Sent For You after Unlimited Potential'),
(19,28353,2,8,28352,'Jonesy Sent For You after Camel Tow');
