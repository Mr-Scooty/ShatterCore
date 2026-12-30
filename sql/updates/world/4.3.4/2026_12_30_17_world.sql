-- The Lost Isles (648). Phase numbers are shared with Vashj'ir. A later
-- Vashj'ir update deleted the complete-but-unrewarded branch of phase 180.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=180 AND `SourceEntry`=4720 AND `ElseGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(26,180,4720,1,28,14245,0,'Lost Isles - Town-In-A-Box complete'),
(26,180,4720,1,8,24868,1,'Lost Isles - Surrender or Else not yet rewarded');

-- Either Oomlot turn-in can be last. Reevaluate phases 181/182 in both orders.
UPDATE `quest_template` SET `Flags`=`Flags` | 0x400000 WHERE `ID`=24925;

-- Only root a castaway with the active or completed introduction (status 3 or 1).
UPDATE `spell_area` SET `quest_start_status`=10 WHERE `area`=4721 AND `quest_start`=14239 AND `spell` IN (69010,69018);

-- Goblin Escape Pods. Chain the four actions from a single use and the swim
-- animation from Just Summoned. A timed thank-you targets the rescuer via
-- the survivor's summoner, since a timed event has no action invoker.
UPDATE `gameobject_template` SET `Data1`=14474, `Data10`=0 WHERE `entry`=195188 AND `Data10`=67474;
UPDATE `smart_scripts` SET `event_type`=61 WHERE `source_type`=1 AND `entryorguid`=195188 AND `id` IN (1,2,3);
UPDATE `smart_scripts` SET `event_type`=61 WHERE `source_type`=0 AND `entryorguid`=34748 AND `id`=1;
UPDATE `smart_scripts` SET `target_type`=23 WHERE `source_type`=0 AND `entryorguid`=34748 AND `id`=2;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=195188 AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(22,1,195188,1,9,14474,'Lost Isles - rescue a survivor only while on Goblin Escape Pods');

-- Keep the town and mine chains in order even when later givers are already visible.
UPDATE `quest_template_addon` SET `PrevQuestID`=14245 WHERE `ID`=27139;
UPDATE `quest_template_addon` SET `PrevQuestID`=24744 WHERE `ID`=24816;
UPDATE `quest_template_addon` SET `NextQuestID`=24864, `ExclusiveGroup`=-24858 WHERE `ID` IN (24858,24859);
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=24864;
UPDATE `quest_template_addon` SET `PrevQuestID`=25110 WHERE `ID` IN (25122,25123);

-- The Slave Pits unlocks Escape Velocity and the appropriate romance quest.
-- Final Confrontation needs Escape Velocity AND one of the two existing alternatives.
UPDATE `quest_template_addon` SET `PrevQuestID`=25213 WHERE `ID` IN (25243,25244);
UPDATE `quest_template_addon` SET `PrevQuestID`=25214 WHERE `ID`=25251;
-- The other two variants also reference missing 15595 spells.
UPDATE `quest_template` SET `RewardSpell`=0 WHERE (`ID`=25203 AND `RewardSpell`=73915) OR (`ID`=25244 AND `RewardSpell`=73962);
