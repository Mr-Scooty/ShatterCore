-- Grim Batol (normal) - Kill the Courier. Each eligible member needs a copy.
DELETE FROM `creature_loot_template` WHERE `Entry` = 40319 AND `Item` = 66927;
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Chance`, `QuestRequired`, `Comment`) VALUES
(40319, 66927, 100, 1, 'Drahga Shadowburner - Missive to Cho''gall');
