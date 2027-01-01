-- Throne of the Four Winds, heroic only. The difficulty templates have their
-- own addon rows, so they do not inherit the Stormling's periodic effects.
UPDATE `creature_template_addon` SET `auras` = '87906 87905'
WHERE `entry` IN (50230,50244) AND COALESCE(`auras`, '') = '';

-- Nezir carries the Conclave's shared loot. Heroic 25 awards six items.
UPDATE `creature_loot_template` SET `MinCount` = 6, `MaxCount` = 6
WHERE `Entry` = 50118 AND `Reference` = 500980;

-- The Heart of Wind awards Essence of the Forlorn separately from the
-- regular heroic pool (including the additional head and shoulder tokens).
-- Use separate draws so three raiders can receive one Essence apiece.
DELETE FROM `reference_loot_template` WHERE `Entry` = 669980 AND `Item` = 66998;
INSERT INTO `reference_loot_template` (`Entry`, `Item`, `Chance`, `Comment`) VALUES
(669980,66998,100,'Essence of the Forlorn - Heroic Al''Akir');

UPDATE `gameobject_loot_template` SET `MinCount` = 6, `MaxCount` = 6
WHERE `Entry` = 36328 AND `Reference` = 34413;
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (35880,36328) AND `Reference` = 669980;
INSERT INTO `gameobject_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `MaxCount`, `Comment`) VALUES
(35880,669980,669980,100,1,'Essence of the Forlorn - 10 Heroic'),
(36328,669980,669980,100,3,'Essence of the Forlorn - 25 Heroic');
