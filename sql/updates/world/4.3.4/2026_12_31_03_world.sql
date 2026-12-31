-- The five levers still target spawn GUIDs from the old keep. Each cell
-- has a distinct door entry within three yards of its own lever.
UPDATE `smart_scripts` SET
    `event_flags` = 2,
    `target_type` = 20,
    `target_param1` = CASE `entryorguid` WHEN 18900 THEN 18934 WHEN 18901 THEN 18936 WHEN 101811 THEN 18935 END,
    `target_param2` = 5,
    `comment` = 'Shadowfang Keep - Lever - Open the adjacent prison cell (Normal)'
WHERE `source_type` = 1 AND `entryorguid` IN (18900,18901,101811) AND `id` = 0;

-- The return levers are on the far side of progression doors. Use the
-- instance's open operation so clicking cannot toggle an open door shut.
UPDATE `smart_scripts` SET
    `event_flags` = 2,
    `action_type` = 34,
    `action_param1` = IF(`entryorguid` = 101812,12,10),
    `action_param2` = 3,
    `target_type` = 1, `target_param1` = 0, `target_param2` = 0,
    `comment` = 'Shadowfang Keep - Lever - Reopen the passage through the instance (Normal)'
WHERE `source_type` = 1 AND `entryorguid` IN (101812,18899) AND `id` = 0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceId` = 1
  AND `SourceEntry` IN (101812,18899) AND `ConditionTypeOrReference` = 13 AND `ConditionValue3` = 2;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(22,1,101812,1,13,0,3,2,0,'Courtyard lever - Baron Ashbury defeated'),
(22,1,18899,1,13,3,3,2,0,'Arugal''s Lair lever - Lord Walden defeated'),
(22,1,18899,1,13,4,1,2,1,'Arugal''s Lair lever - Lord Godfrey encounter not in progress');
