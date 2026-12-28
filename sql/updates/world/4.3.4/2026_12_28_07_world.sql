-- The Deepholm expedition and the command boards lead to the same caravan.
-- A breadcrumb may be skipped. A NextQuestID would instead require its reward.
UPDATE `quest_template_addon` SET `NextQuestID`=0, `BreadcrumbForQuestId`=27004 WHERE `ID`=27952;
UPDATE `quest_template_addon` SET `NextQuestID`=0, `BreadcrumbForQuestId`=27005 WHERE `ID`=27953;
UPDATE `quest_template_addon` SET `NextQuestID`=27041 WHERE `ID`=27005;
UPDATE `quest_template_addon` SET `NextQuestID`=27059 WHERE `ID`=27041;
UPDATE `quest_template_addon` SET `NextQuestID`=28293 WHERE `ID`=27059;
UPDATE `quest_template_addon` SET `NextQuestID`=28296 WHERE `ID`=28293;
UPDATE `quest_template_addon` SET `NextQuestID`=0, `BreadcrumbForQuestId`=27003 WHERE `ID` IN (28295,28296,28557,28558);

-- Lost City. Negative groups require every member to have been rewarded.
UPDATE `quest_template_addon` SET `PrevQuestID`=27003 WHERE `ID`=27922;
UPDATE `quest_template_addon` SET `PrevQuestID`=27922, `ExclusiveGroup`=-27923 WHERE `ID` IN (27923,27924,28105);
UPDATE `quest_template_addon` SET `PrevQuestID`=28105 WHERE `ID`=28112;

-- Ramkahen, the Seal of the Sun King and Orsis
UPDATE `quest_template_addon` SET `PrevQuestID`=28112, `ExclusiveGroup`=-28141 WHERE `ID` IN (28141,28145);
UPDATE `quest_template_addon` SET `PrevQuestID`=28141 WHERE `ID`=28502;
UPDATE `quest_template_addon` SET `PrevQuestID`=28112 WHERE `ID`=28250;
UPDATE `quest_template_addon` SET `PrevQuestID`=28135 WHERE `ID` IN (27519,27595);
UPDATE `quest_template_addon` SET `PrevQuestID`=27519 WHERE `ID`=28845;
UPDATE `quest_template_addon` SET `PrevQuestID`=27706 WHERE `ID`=27628;

-- All three advisors can offer the decision, but only after the last vote.
UPDATE `quest_template_addon` SET `PrevQuestID`=27628 WHERE `ID` IN (27629,27630,27631);
UPDATE `quest_template_addon` SET `PrevQuestID`=27630, `ExclusiveGroup`=-27836 WHERE `ID` IN (27836,27837);
UPDATE `quest_template_addon` SET `PrevQuestID`=27836 WHERE `ID`=28611;
UPDATE `quest_template_addon` SET `PrevQuestID`=27631 WHERE `ID` IN (28198,28200,28201);
UPDATE `quest_template_addon` SET `ExclusiveGroup`=-27738 WHERE `ID` IN (27738,27838,28291);

-- Nahom and the siege of Neferset City
UPDATE `quest_template_addon` SET `PrevQuestID`=28533 WHERE `ID`=28561;
UPDATE `quest_template_addon` SET `PrevQuestID`=28561 WHERE `ID` IN (28498,28499);
UPDATE `quest_template_addon` SET `PrevQuestID`=28498 WHERE `ID`=28500;
UPDATE `quest_template_addon` SET `PrevQuestID`=28500 WHERE `ID`=28501;
UPDATE `quest_template_addon` SET `PrevQuestID`=28623, `ExclusiveGroup`=-28480 WHERE `ID` IN (28480,28483,28486);
UPDATE `quest_template_addon` SET `PrevQuestID`=28480 WHERE `ID`=28520;
UPDATE `quest_template_addon` SET `PrevQuestID`=28520 WHERE `ID`=28870;

-- The Surveyor's Outpost. The communicator starts its own quest.
UPDATE `quest_template_addon` SET `PrevQuestID`=28501 WHERE `ID`=27755;
UPDATE `quest_template_addon` SET `PrevQuestID`=27760, `ExclusiveGroup`=-27761 WHERE `ID` IN (27761,27777);
UPDATE `quest_template_addon` SET `PrevQuestID`=27778 WHERE `ID`=27779;

-- Khartut's Tomb and the Chamber of the Stars
UPDATE `quest_template_addon` SET `PrevQuestID`=28112, `BreadcrumbForQuestId`=27141 WHERE `ID`=27993;
UPDATE `quest_template_addon` SET `PrevQuestID`=28112 WHERE `ID`=27141;
UPDATE `quest_template_addon` SET `PrevQuestID`=27141, `ExclusiveGroup`=-27176 WHERE `ID` IN (27176,27179);
UPDATE `quest_template_addon` SET `PrevQuestID`=27141 WHERE `ID`=27187;
UPDATE `quest_template_addon` SET `PrevQuestID`=27196 WHERE `ID`=27541;
-- Be Prepared can start from either the rope or Harrison. Both lead to Tipping the Balance.
UPDATE `quest_template_addon` SET `PrevQuestID`=27511 WHERE `ID` IN (27517,28602);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=27431 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=27549;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,27431,8,27549,'Tipping the Balance requires By the Light of the Stars as well as Be Prepared');
UPDATE `quest_template_addon` SET `PrevQuestID`=27431 WHERE `ID`=27627;

-- Obelisk of the Sun. Finding the book on an officer leads to Belloc.
UPDATE `quest_template_addon` SET `PrevQuestID`=27669 WHERE `ID`=27899;
UPDATE `quest_template_addon` SET `PrevQuestID`=27899, `ExclusiveGroup`=-27900 WHERE `ID` IN (27900,27901);
UPDATE `quest_template_addon` SET `PrevQuestID`=27903 WHERE `ID`=27905;
UPDATE `quest_template_addon` SET `NextQuestID`=0 WHERE `ID`=27925; -- deprecated book quest
UPDATE `quest_template_addon` SET `NextQuestID`=0, `BreadcrumbForQuestId`=27926 WHERE `ID`=28132;
UPDATE `quest_template_addon` SET `PrevQuestID`=27899 WHERE `ID`=27926;

-- Schnottz's Landing. The vulture quest is offered while hunting for the guests.
UPDATE `quest_template_addon` SET `PrevQuestID`=27926 WHERE `ID`=27940;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=27940 AND `ConditionTypeOrReference`=14 AND `ConditionValue1` IN (27928,27939);
UPDATE `quest_template_addon` SET `ExclusiveGroup`=-27942 WHERE `ID` IN (27942,27943);
UPDATE `quest_template_addon` SET `PrevQuestID`=28187 WHERE `ID`=28194;
UPDATE `quest_template_addon` SET `ExclusiveGroup`=-28194 WHERE `ID` IN (28194,28195);

-- Oasis of Vir'sar, the Chamber of the Moon and Pilgrim's Precipice
UPDATE `quest_template_addon` SET `PrevQuestID`=28274, `ExclusiveGroup`=-28350 WHERE `ID` IN (28350,28351,28352);
UPDATE `quest_template_addon` SET `PrevQuestID`=28350, `BreadcrumbForQuestId`=28271 WHERE `ID`=28353;
UPDATE `quest_template_addon` SET `PrevQuestID`=28274, `ExclusiveGroup`=-28271 WHERE `ID` IN (28271,28272);
UPDATE `quest_template_addon` SET `PrevQuestID`=28363 WHERE `ID`=28376;
UPDATE `quest_template_addon` SET `PrevQuestID`=28404 WHERE `ID`=28482;
UPDATE `quest_template_addon` SET `PrevQuestID`=28497 WHERE `ID`=28736;
