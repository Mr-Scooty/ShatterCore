-- Shadowfang Keep, normal. The level 18-20 Charger and Stone Sleeper
-- retained the old 7.5 multiplier. Match the Fel Steed and the other
-- level 19-20 keep elites with the same base damage and two-second swing.
UPDATE `creature_template` SET `DamageModifier` = 1.7
WHERE `entry` IN (3865,3870) AND `DamageModifier` = 7.5;

-- Use the keep's level-appropriate coin ranges. The Dark Creeper had
-- a heroic purse and the other new undead had no coins at all.
UPDATE `creature_template` SET `mingold` = 23, `maxgold` = 35 WHERE `entry` = 47131;
UPDATE `creature_template` SET `mingold` = 25, `maxgold` = 37 WHERE `entry` = 47132;
UPDATE `creature_template` SET `mingold` = 99, `maxgold` = 134
WHERE `entry` IN (47134,47135,47140,47143,47145,47231,47232);
UPDATE `creature_template` SET `mingold` = 121, `maxgold` = 163
WHERE `entry` IN (47136,47137,47138,47141,47146);
-- Deathsworn Captain is the other level 21 named elite on this map.
UPDATE `creature_template` SET `mingold` = 207, `maxgold` = 276
WHERE `entry` IN (46962,3887,4278,46963,46964) AND `mingold` = 7000 AND `maxgold` = 8000;

-- The heroic templates already have their own loot. Remove the level 80+
-- drops and the unrelated references, including the Wetlands quest items
-- Dragonmaw War Banner and Dragonmaw Shinbone in 45004.
DELETE FROM `creature_loot_template`
WHERE `Entry` IN (47131,47132,47134,47135,47136,47137,47138,47140,47141,47143,47145,47146,47231,47232)
  AND (`Item` IN (53010,58266,59230,68197,68198) OR `Reference` IN (45000,45004));

-- Stone Sleepers were unlootable. Their common drop is Tinted Rock.
UPDATE `creature_template` SET `lootid` = 3870 WHERE `entry` = 3870;
DELETE FROM `creature_loot_template` WHERE `Entry` = 3870 AND `Item` = 56034;
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`Comment`) VALUES
(3870,56034,27,'Stone Sleeper - Tinted Rock');

-- Use the normal Haunted Servitor's level bracket for missing world drops
-- and the Wailing Guardsman's eleven rare Shadowfang Keep zone drops.
-- Keep the creatures' individual rolls and all personal class objectives.
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`GroupId`,`MinCount`,`MaxCount`)
SELECT t.`entry`, l.`Item`, l.`Reference`, l.`Chance`, l.`GroupId`, l.`MinCount`, l.`MaxCount`
FROM `creature_template` t
JOIN `creature_loot_template` l ON
    (l.`Entry` = 3875 AND (l.`Reference` IN (24059,24060,24061,24062,24063,24064,24065,24070,24077,24078)
        OR (t.`entry` <> 3870 AND l.`Item` IN (929,1205,3385,4306))))
 OR (l.`Entry` = 3877 AND l.`Item` IN (1318,1482,1483,1484,1489,1935,1974,2205,2292,2807,3194))
LEFT JOIN `creature_loot_template` existing ON existing.`Entry` = t.`entry` AND existing.`Item` = l.`Item`
WHERE t.`entry` IN (3870,47131,47132,47134,47135,47136,47137,47138,47140,47141,47143,47145,47146,47231,47232)
  AND existing.`Entry` IS NULL;
