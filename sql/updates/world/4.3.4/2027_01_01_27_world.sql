-- The heroic difficulty templates predate creature_template_model.
-- Copy each display from the base creature without overwriting custom models.
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`, `VerifiedBuild`)
SELECT d.`entry`, m.`Idx`, m.`CreatureDisplayID`, m.`Probability`, m.`VerifiedBuild`
FROM `creature_template` t
JOIN `creature_template` d ON d.`entry` IN (t.`difficulty_entry_2`, t.`difficulty_entry_3`)
JOIN `creature_template_model` m ON m.`CreatureID` = t.`entry`
LEFT JOIN `creature_template_model` existing ON existing.`CreatureID` = d.`entry` AND existing.`Idx` = m.`Idx`
WHERE t.`entry` IN (52524,52447,53745,53734,53375,53520) AND d.`entry` BETWEEN 990002 AND 990015
    AND existing.`CreatureID` IS NULL;

-- Both difficulties fight the same packs. Remove superseded heroic-only
-- events before enabling the shared combat events. Keep the death counters.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND
    ((`entryorguid` = 53635 AND `id` IN (1,2) AND `event_flags` = 24 AND `action_param1` IN (99974,100634)) OR
     (`entryorguid` = 53642 AND `id` = 0 AND `event_flags` = 24 AND `action_param1` = 99647) OR
     (`entryorguid` = 53187 AND `id` = 3 AND `event_flags` = 25 AND `action_param1` = 100742));
UPDATE `smart_scripts` SET `event_flags` = `event_flags` | 24
WHERE `source_type` = 0 AND `id` BETWEEN 40 AND 49 AND `event_flags` IN (6,7)
    AND `entryorguid` IN (53094,53095,53096,53116,53119,53120,53121,53127,53128,53129,53130,53134,53141,
        53167,53185,53187,53188,53206,53244,53545,53575,53616,53617,53619,53622,53630,53635,53639,
        53642,53732,53901,54143,54144,54145,54161);
