-- Shadowfang Keep prison. Use the existing build 15595 broadcast texts
-- for Ashbury, the prisoners and the normal three-second Stay of Execution cast.
DELETE FROM `creature_text` WHERE
    (`CreatureID` = 46962 AND `GroupID` IN (7,8,9,10))
 OR (`CreatureID` = 47862 AND `GroupID` = 1)
 OR (`CreatureID` = 47865 AND `GroupID` IN (0,1));

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT c.`CreatureID`,c.`GroupID`,c.`ID`,b.`Text`,c.`Type`,100,b.`ID`,c.`comment`
FROM (
    SELECT 46962 AS `CreatureID`,7 AS `GroupID`,0 AS `ID`,12 AS `Type`,48730 AS `BroadcastTextId`,'Baron Ashbury - Taunt Maleb' AS `comment`
    UNION ALL SELECT 46962,8,0,12,48731,'Baron Ashbury - Taunt the troopers'
    UNION ALL SELECT 46962,9,0,14,48818,'Baron Ashbury - Slay'
    UNION ALL SELECT 46962,9,1,14,48819,'Baron Ashbury - Slay'
    UNION ALL SELECT 46962,10,0,41,50412,'Baron Ashbury - Stay of Execution (Normal)'
    UNION ALL SELECT 47862,1,0,12,48846,'Magistrate Henry Maleb - Cheer'
    UNION ALL SELECT 47865,0,0,12,48732,'Forsaken Trooper - Reply to Ashbury'
    UNION ALL SELECT 47865,1,0,12,48847,'Forsaken Trooper - Cheer'
) c JOIN `broadcast_text` b ON b.`ID` = c.`BroadcastTextId`;

-- Maleb's reply and the three mastiff emotes already exist.
UPDATE `creature_text` SET `BroadcastTextId` = 48733 WHERE `CreatureID` = 47862 AND `GroupID` = 0 AND `ID` = 0;
UPDATE `creature_text` SET `BroadcastTextId` = CASE `ID` WHEN 0 THEN 48843 WHEN 1 THEN 48845 WHEN 2 THEN 48842 END
WHERE `CreatureID` = 48124 AND `GroupID` = 0 AND `ID` IN (0,1,2);
