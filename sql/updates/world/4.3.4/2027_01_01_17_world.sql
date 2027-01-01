-- Blackwing Descent, heroic only. Allow lethal damage to Magmaw's body
-- and to Onyxia once Nefarian has landed. Both exposed heads stay protected.
UPDATE `creature_template` SET `StaticFlags` = `StaticFlags` & ~0x00000008
WHERE `entry` IN (51102,51103,51117,51118);

-- 25-player heroic rewards. Toxitron holds Omnotron's shared loot.
UPDATE `creature_onkill_reward` SET `CurrencyCount1` = 4500
WHERE `creature_id` IN (49052,51103) AND `CurrencyId1` = 396;

UPDATE `creature_loot_template` SET `MinCount` = 6, `MaxCount` = 6
WHERE (`Entry`,`Reference`) IN ((51103,511020),(49052,490510),(47776,477750),
    (49585,495840),(49986,499740),(51106,413761));

-- The January 2011 token move left the gloves on Magmaw in both sizes.
DELETE FROM `creature_loot_template` WHERE `Entry` IN (49584,49585) AND `Reference` = 495841;
DELETE FROM `reference_loot_template` WHERE `Entry` = 495841 AND `Item` IN (67429,67430,67431);

-- Roll a separate helm token for each of Nefarian's three 25H token slots.
DELETE FROM `creature_loot_template` WHERE `Entry` = 51106 AND (`Item` IN (65000,65001,65002) OR `Reference` = 511061);
DELETE FROM `reference_loot_template` WHERE `Entry` = 511061 AND `Item` IN (65000,65001,65002);
INSERT INTO `reference_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`) VALUES
(511061,65000,0,1),
(511061,65001,0,1),
(511061,65002,0,1);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`MinCount`,`MaxCount`) VALUES
(51106,511061,511061,100,3,3);
