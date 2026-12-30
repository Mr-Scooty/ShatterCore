-- Gilneas. The Last Stand movie leads to the personal stocks scene.
UPDATE `quest_template_addon` SET `PrevQuestID`=14159 WHERE `ID`=14204;
UPDATE `quest_template_addon` SET `PrevQuestID`=14222 WHERE `ID`=14375;
UPDATE `quest_template_addon` SET `PrevQuestID`=14375 WHERE `ID`=14313;

-- The three Duskhaven errands are independent. The old positive exclusive
-- groups locked out the other two families after helping the first one.
UPDATE `quest_template_addon` SET `NextQuestID`=0, `ExclusiveGroup`=0 WHERE `ID` IN (14400,14401,14404,14406,14416);
UPDATE `quest_template_addon` SET `PrevQuestID`=14400 WHERE `ID`=14401;
UPDATE `quest_template_addon` SET `PrevQuestID`=14401 WHERE `ID`=14402;
UPDATE `quest_template_addon` SET `PrevQuestID`=14403 WHERE `ID` IN (14404,14412);
UPDATE `quest_template_addon` SET `PrevQuestID`=14404 WHERE `ID`=14405;
UPDATE `quest_template_addon` SET `PrevQuestID`=14406 WHERE `ID`=14416;
UPDATE `quest_template_addon` SET `NextQuestID`=14465, `ExclusiveGroup`=-14402 WHERE `ID` IN (14402,14405,14463);

-- Restore handoffs in the long shared post-flood phase. The Gilneas City
-- battle, the harbor assault and the evacuation must happen in that order.
UPDATE `quest_template_addon` SET `PrevQuestID`=24472 WHERE `ID`=24483;
UPDATE `quest_template_addon` SET `PrevQuestID`=24483 WHERE `ID`=24495;
UPDATE `quest_template_addon` SET `NextQuestID`=24578, `ExclusiveGroup`=-24495 WHERE `ID` IN (24495,24501);
UPDATE `quest_template_addon` SET `PrevQuestID`=24617 WHERE `ID`=24628;
UPDATE `quest_template_addon` SET `PrevQuestID`=24627 WHERE `ID`=24646;
UPDATE `quest_template_addon` SET `PrevQuestID`=24592 WHERE `ID`=24677;
UPDATE `quest_template_addon` SET `PrevQuestID`=24677 WHERE `ID` IN (24674,24675);
UPDATE `quest_template_addon` SET `PrevQuestID`=24575 WHERE `ID`=24676;
UPDATE `quest_template_addon` SET `PrevQuestID`=24681 WHERE `ID`=26706;
UPDATE `quest_template_addon` SET `PrevQuestID`=26706 WHERE `ID`=14434;
