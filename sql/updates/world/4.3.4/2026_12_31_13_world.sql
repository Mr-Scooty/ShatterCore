-- End Time breadcrumbs and the city travel option from build 15595.
DELETE FROM `creature_queststarter` WHERE `id` = 52408 AND `quest` = 30095;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (52408, 30095);
DELETE FROM `creature_questender` WHERE `id` = 54476 AND `quest` = 30095;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (54476, 30095);
UPDATE `quest_template_addon` SET `PrevQuestID` = 0 WHERE `ID` = 30096;
UPDATE `quest_template_addon` SET `BreadcrumbForQuestId` = 30096 WHERE `ID` IN (30094, 30095);
UPDATE `quest_template_addon` SET `PrevQuestID` = 30097 WHERE `ID` = 30104;

-- The old, overlapping Ziradormi is a post-Cataclysm spawn.
DELETE FROM `creature_addon` WHERE `guid` = 258763;
DELETE FROM `creature` WHERE `guid` = 258763 AND `id` = 52382 AND `map` = 1;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (52382, 52408);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (12760, 12763) AND `OptionID` = 1;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`) VALUES
(12760, 1, 0, 'I am ready to meet Nozdormu at the End Time.', 56606, 1, 1),
(12763, 1, 0, 'I am ready to meet Nozdormu at the End Time.', 56606, 1, 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (12760, 12763) AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(15, 12760, 1, 47, 30094, 10, 'Ziradormi - Offer Time Travel while The End Time is in the quest log'),
(15, 12763, 1, 47, 30095, 10, 'Coridormi - Offer Time Travel while The End Time is in the quest log');
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (52382, 52408) AND `id` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(52382, 0, 0, 62, 100, 12760, 1, 11, 110134, 2, 7, 'Ziradormi - On gossip select - Time Travel'),
(52408, 0, 0, 62, 100, 12763, 1, 11, 110134, 2, 7, 'Coridormi - On gossip select - Time Travel');
