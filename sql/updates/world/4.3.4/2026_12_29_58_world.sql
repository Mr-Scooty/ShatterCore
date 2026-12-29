-- The Earthshrines already use quest invisibility 10 for the temporary
-- Maelstrom portal. Give the five permanent portals independent channels (5-9).
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`)
SELECT `guid`, `portalType`, 100 FROM (
    SELECT `guid`, CASE
        WHEN `id` IN (207692,207688) THEN 13 -- Hyjal
        WHEN `id` IN (207691,207690) THEN 14 -- Vashj'ir
        WHEN `id` IN (207693,207689) THEN 15 -- Deepholm
        WHEN `id` IN (207695,207687) THEN 16 -- Uldum
        WHEN `id` IN (207694,207686) THEN 17 -- Twilight Highlands
    END AS `portalType`
    FROM `gameobject` WHERE (`map`=0 AND `id` BETWEEN 207691 AND 207695)
        OR (`map`=1 AND `id` BETWEEN 207686 AND 207690)
) AS `portals`
ON DUPLICATE KEY UPDATE `invisibilityType`=`portalType`, `invisibilityValue`=100;

-- Detect only unlocked destinations while in the corresponding shrine.
DELETE FROM `spell_area` WHERE `area` IN (5428,5429) AND `spell` IN (94566,94567,94568,94569,94570);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`,`gender`) VALUES
(94566,5428,25316,3,64,2), -- As Hyjal Burns
(94566,5429,25316,3,64,2),
(94567,5428,14482,3,64,2), -- Call of Duty
(94567,5429,25924,3,64,2),
(94568,5428,27123,3,64,2), -- Deepholm, Realm of Earth
(94568,5429,27123,3,64,2),
(94569,5428,28112,3,64,2), -- Escape From the Lost City
(94569,5429,28112,3,64,2),
(94570,5428,27537,3,64,2), -- Any Portal in a Storm
(94570,5429,26784,3,64,2); -- Muddied Waters

-- Spellcaster objects cast on the player (target 1). Enforce access on
-- use as well as visibility. Tol Barad stays visible even below level 85.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `ConditionTarget`=1 AND
    ((`ConditionTypeOrReference`=8 AND `SourceEntry` IN (94565,84515,84513,94564,85545,82621))
     OR (`ConditionTypeOrReference`=27 AND `SourceEntry` IN (88339,88341)));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(17,94565,8,1,25316,0,'Portal to Hyjal - Require As Hyjal Burns'),
(17,84515,8,1,27123,0,'Stormwind portal to Deepholm - Require Deepholm, Realm of Earth'),
(17,84513,8,1,27123,0,'Orgrimmar portal to Deepholm - Require Deepholm, Realm of Earth'),
(17,94564,8,1,28112,0,'Portal to Uldum - Require Escape From the Lost City'),
(17,85545,8,1,27537,0,'Portal to Highbank - Require Any Portal in a Storm'),
(17,82621,8,1,26784,0,'Portal to Dragonmaw Port - Require Muddied Waters'),
(17,88339,27,1,85,3,'Stormwind portal to Tol Barad - Require level 85'),
(17,88341,27,1,85,3,'Orgrimmar portal to Tol Barad - Require level 85');

-- The two server-side Vashj'ir spells have no teleport effects. Select the
-- appropriate refuge and check Call of Duty in the gameobject script.
UPDATE `gameobject_template` SET `ScriptName`='go_earthshrine_vashjir' WHERE `entry` IN (207690,207691);
-- The Western Earthshrine portal's origin is inside the platform. As for
-- other player-cast portals, let the interacting player cast the teleport.
UPDATE `gameobject_template` SET `Data6`=1 WHERE `entry`=206595 AND `Data0`=88341;
