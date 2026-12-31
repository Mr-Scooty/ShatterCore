-- End Time (938). A single equipment roll per Echo, with the two exclusive
-- items sharing half the roll. Preserve unrelated rolls such as the pet.
UPDATE `creature_loot_template`
SET `GroupId`=1, `Chance`=IF(`Item` BETWEEN 72808 AND 72815,25,0)
WHERE `Entry` IN (54123,54431,54445,54544) AND `Item` BETWEEN 72798 AND 72815;

-- Murozond's Temporal Cache. Roll the same group twice without replacement.
-- Keep the separate Chaos Orb roll and its original conditions.
DELETE FROM `reference_loot_template` WHERE `Entry`=93800;
INSERT INTO `reference_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`,`Comment`) VALUES
(93800,72816,0,1,'End Time - Murozond'),
(93800,72817,0,1,'End Time - Murozond'),
(93800,72818,0,1,'End Time - Murozond'),
(93800,72819,0,1,'End Time - Murozond'),
(93800,72820,0,1,'End Time - Murozond'),
(93800,72821,0,1,'End Time - Murozond'),
(93800,72822,0,1,'End Time - Murozond'),
(93800,72823,0,1,'End Time - Murozond'),
(93800,72824,0,1,'End Time - Murozond'),
(93800,72825,0,1,'End Time - Murozond'),
(93800,72826,0,1,'End Time - Murozond'),
(93800,72897,0,1,'End Time - Murozond');
DELETE FROM `gameobject_loot_template` WHERE `Entry`=40346 AND (`Item` BETWEEN 72816 AND 72826 OR `Item`=72897 OR `Reference`=93800);
INSERT INTO `gameobject_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`MaxCount`,`Comment`) VALUES
(40346,93800,93800,100,2,'End Time - Murozond\'s Temporal Cache');

-- Rupture Ground summons 54566. Its periodic aura casts both Erupting Lava
-- and Ruptured Ground. Neither it nor the Blighted Arrows marker is a target.
UPDATE `creature_template` SET `unit_flags`=`unit_flags` | 33554432 WHERE `entry` IN (54403,54566);
UPDATE `creature_template_addon` SET `auras`='102128' WHERE `entry`=54566;

-- The other four bosses already have the corresponding build 15595 health.
UPDATE `creature_template` SET `HealthModifier`=60 WHERE `entry`=54123 AND `HealthModifier`=80;

-- These entries still used the base melee multiplier of 1. Estimate melee
-- against other level 85 heroics, accounting for Baine's faster swings.
UPDATE `creature_template` SET `DamageModifier`=CASE
    WHEN `entry`=54432 THEN 100
    WHEN `entry`=54431 THEN 75
    WHEN `entry`=54123 THEN 65
    WHEN `entry` IN (54543,54552,54923,54687,54507) THEN 40
    WHEN `entry` IN (54553,54690,54691,54693,54920) THEN 25
    WHEN `entry` IN (54512,54701,54511) THEN 15
    ELSE 8 END
WHERE `entry` IN (54432,54431,54123,54543,54552,54923,54687,54507,54553,54690,54691,54693,54920,54512,54701,54511,54688,54699,54700,54517)
  AND `DamageModifier`=1;
