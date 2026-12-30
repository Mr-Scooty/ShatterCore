-- The Dun Morogh story concludes in the High Seat (quest sort 1537).
UPDATE `quest_template` SET `RewardNextQuest`=26118 WHERE `ID`=26112;
UPDATE `quest_template_addon` SET `PrevQuestID`=26112 WHERE `ID`=26118;
UPDATE `creature_template` SET `ScriptName`='npc_high_seat_moira' WHERE `entry`=42129;
UPDATE `creature_template` SET `ScriptName`='npc_arrested_slaghammer' WHERE `entry`=42153;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` IN (13,17) AND `SourceEntry`=78628;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(17,0,78628,0,9,0,26118,0,0,'Sturdy Manacles require Seize the Ambassador'),
(17,0,78628,0,31,1,3,42146,0,'Sturdy Manacles target Ambassador Slaghammer'),
(13,2,78628,0,31,0,3,42146,0,'Arrest summons the prisoner at the embassy ambassador');
