-- Normal Firelands. Only the gear and tier-token references select a loot
-- group. A quest item must not win the roll for every other bonus drop.
UPDATE `creature_loot_template` SET `GroupId` = 0
WHERE `Entry` IN (52498,53576,52558,52559,53691,53979,52530,54044,53494,53587,52571,53856)
    AND `Reference` = 0 AND `Item` IN (69237,69815,71141,71665,71716);
UPDATE `gameobject_loot_template` SET `GroupId` = 0
WHERE `Entry` IN (40061,40107) AND `Reference` = 0 AND `Item` IN (69224,69237,69815,71141);

-- Regular boss drops. Staghelm and the Cache of the Firelord have separate
-- references for the shoulder and helm tokens.
UPDATE `creature_loot_template` SET `MinCount` = 2, `MaxCount` = 2
WHERE `Entry` IN (52498,52558) AND `Reference` IN (34390,34392);
UPDATE `creature_loot_template` SET `MinCount` = 5, `MaxCount` = 5
WHERE `Entry` IN (53576,52559,53979,54044,53587,53856) AND `Reference` IN (34390,34392,34395,34398,34401,34405);
UPDATE `creature_loot_template` SET `MinCount` = 2, `MaxCount` = 2
WHERE `Entry` = 53856 AND `Reference` = 34403;

-- Avengers of Hyjal. RewardOnKill uses the difficulty template, including
-- Rhyolith's final form. Ragnaros retreats and uses 101620/101621 instead.
INSERT INTO `creature_onkill_reward` (`creature_id`, `RewOnKillRepFaction1`, `MaxStanding1`, `RewOnKillRepValue1`)
SELECT t.`entry`, 1204, 7, IF(t.`entry` IN (53494,53587,52571,53856), 400, 250)
FROM `creature_template` t LEFT JOIN `creature_onkill_reward` r ON r.`creature_id` = t.`entry`
WHERE t.`entry` IN (52498,53576,53772,53773,53691,53979,52530,54044,53494,53587,52571,53856)
    AND r.`creature_id` IS NULL;

-- Friendly is the last rewarding rank for ordinary packs. The large packs
-- and Flamewaker Animators continue through Honored.
INSERT INTO `creature_onkill_reward` (`creature_id`, `RewOnKillRepFaction1`, `MaxStanding1`, `RewOnKillRepValue1`)
SELECT d.`entry`, 1204,
    IF(t.`entry` IN (53115,53187,53188,53786,53791,53901,54143,54161), 5, 4),
    CASE WHEN t.`entry` IN (53115,53188,53786,53791,53901,54143,54161) THEN 50
         WHEN t.`entry` IN (53096,53127,53206,53244,53631,53732) THEN 5
         ELSE 15 END
FROM `creature_template` t
JOIN `creature_template` d ON d.`entry` IN (t.`entry`, t.`difficulty_entry_1`)
LEFT JOIN `creature_onkill_reward` r ON r.`creature_id` = d.`entry`
WHERE t.`entry` IN (53094,53095,53096,53102,53115,53116,53119,53120,53121,53127,53128,53129,53130,53134,53141,
    53167,53185,53187,53188,53206,53209,53222,53223,53224,53244,53545,53575,53616,53617,53619,53631,53635,
    53639,53640,53642,53648,53732,53786,53791,53793,53901,54073,54143,54161) AND r.`creature_id` IS NULL;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (101620,101621)
    AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 4;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `Comment`) VALUES
(13,1,101620,31,4,'Ragnaros - Award reputation to players on normal 10'),
(13,1,101621,31,4,'Ragnaros - Award reputation to players on normal 25');
