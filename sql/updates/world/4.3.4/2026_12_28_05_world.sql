-- At levels 14-17 creature_classlevelstats has real health and weapon damage
-- only in the classic columns. Other expansions return 1 base HP and 0 damage.
-- Bovaal Whitehorn, Stone Guard Kurjack and the Orgrimmar Defenders (map 389).
UPDATE `creature_template` SET `exp`=0 WHERE `entry` IN (44216,44217,44223) AND `maxlevel`<=17;
-- Defias Squallshaper (map 36, normal).
UPDATE `creature_template` SET `exp`=0 WHERE `entry`=48521 AND `maxlevel`=15;

-- The two summoned elites at the Naralex ritual have no map spawns.
-- Use the same estimated melee scaling as all 17 placed WC elite templates,
-- including the other level 19 snakes and the level 20 bosses.
UPDATE `creature_template` SET `DamageModifier`=1.7
WHERE `entry` IN (3654,5762) AND `minlevel` IN (19,20) AND `DamageModifier`=7.5;
