-- Deadmines normal (map 36). The 2016_06_09 import put high-level melee
-- multipliers and money on level 14-16 templates. Approximate missing normal
-- values using the low-level elite damage baseline and comparable same-level
-- money drops. Leave zero-money creatures, summons and difficulty entries alone.
UPDATE `creature_template` SET `DamageModifier`=1.7
WHERE `entry` IN (43778,47162,47296,47297,47403,47404,47626,47739,48230,48262,48279,48338,48351,48417,48418,48421,48445,48502,48505,48521,48522)
  AND `minlevel` IN (15,16) AND `DamageModifier`>2;

UPDATE `creature_template` SET `DamageModifier`=1
WHERE `entry` IN (48419,48420,48447,48450,48451) AND `minlevel`=14 AND `DamageModifier`>2;

UPDATE `creature_template` SET `mingold`=40, `maxgold`=57
WHERE `entry` IN (48229,48278,48419,48420,48441) AND `minlevel`=14 AND `mingold`>2000;
UPDATE `creature_template` SET `mingold`=62, `maxgold`=86
WHERE `entry` IN (48230,48262,48279,48338,48417,48418,48421,48445,48502,48505,48521,48522)
  AND `minlevel`=15 AND `mingold`>2000;
UPDATE `creature_template` SET `mingold`=94, `maxgold`=128
WHERE `entry` IN (43778,47162,47296,47626,47739) AND `minlevel`=16 AND `mingold`>2000;

-- JournalEncounterItem.dbc (15595), encounter 89, normal. Preserve the
-- existing equal-chance group with the mace and gloves.
UPDATE `creature_loot_template` SET `Item`=5444
WHERE `Entry`=47162 AND `Item`=5194 AND `Reference`=0 AND `GroupId`=1;

-- Remove level 80-81 cloth, food and vendor trash from normal loot pools.
-- Keep low-level references 45008/45009 and the individual rare drops.
DELETE FROM `creature_loot_template`
WHERE `Entry` IN (48229,48230,48262,48278,48279,48417,48418,48419,48420,48421,48441,48445,48502,48505,48521,48522)
  AND `Reference`=0 AND `Item` IN (53010,58256,58268,68197,68198);
