-- Avengers of Hyjal. Actual heroic kills use the difficulty templates,
-- including the final form of Rhyolith. Normal Ragnaros retreats instead.
INSERT INTO `creature_onkill_reward` (`creature_id`, `RewOnKillRepFaction1`, `MaxStanding1`, `RewOnKillRepValue1`)
SELECT d.`entry`, 1204, 7, IF(t.`entry` IN (53494,52571,52409), 800, 500)
FROM `creature_template` t
JOIN `creature_template` d ON d.`entry` IN (t.`difficulty_entry_2`, t.`difficulty_entry_3`)
LEFT JOIN `creature_onkill_reward` r ON r.`creature_id` = d.`entry`
WHERE t.`entry` IN (52498,53772,53691,52530,53494,52571,52409) AND r.`creature_id` IS NULL;

-- Keep the random gear group independent of mounts, materials and quest drops.
UPDATE `creature_loot_template` SET `GroupId` = 0
WHERE `Entry` IN (52560,52561,53577,53578,54045,54046,53588,53589,53798,53799,53857,53858,54079,54080)
    AND `Reference` = 0 AND `Item` IN (69224,69237,69815,71141,71665,71716);
UPDATE `creature_loot_template` SET `Chance` = 100
WHERE `Entry` IN (53798,53799) AND `Item` = 69224;

-- Heroic Ragnaros has his own corpse loot rather than a cache.
DELETE FROM `creature_loot_template` WHERE `Entry` IN (53798,53799) AND `Item` = 71141;
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`QuestRequired`,`MinCount`,`MaxCount`,`Comment`) VALUES
(53798,71141,80,1,1,1,'Eternal Ember (Quest Item)'),
(53799,71141,80,1,1,3,'Eternal Ember (Quest Item)');
UPDATE `creature_loot_template` SET `Chance` = 80, `MaxCount` = IF(`Entry` IN (52560,53577,54045,53588,53857,54079),1,3)
WHERE `Entry` IN (52560,52561,53577,53578,54045,54046,53588,53589,53857,53858,54079,54080) AND `Item` = 71141;
UPDATE `creature_loot_template` SET `MinCount` = 60, `MaxCount` = 65
WHERE `Entry` IN (52561,53578,54046,53589,53799,53858,54080) AND `Item` = 69815;

-- The armor tokens are separate rolls. Correct the mixed 6-8 item counts
-- and the 25-player tables that still used the 10-player token count.
UPDATE `creature_loot_template` SET `MinCount` = 2, `MaxCount` = 2
WHERE `Entry` IN (52560,53577,54045,53588,53798,53857,54079) AND `Reference` IN (34391,34393,34396,34399,34402,34406,34410);
UPDATE `creature_loot_template` SET `MinCount` = 6, `MaxCount` = 6
WHERE `Entry` IN (52561,53578,54046,53589,53799,53858,54080) AND `Reference` IN (34391,34393,34396,34399,34402,34406,34410);
UPDATE `creature_loot_template` SET `MinCount` = 2, `MaxCount` = 2
WHERE `Entry` IN (54080,54046,53589,53858,53799) AND `Reference` IN (34394,34397,34400,34404,34408);
