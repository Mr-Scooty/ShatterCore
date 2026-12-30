-- The human level 20 mail (224) contains Randal Hunter's pamphlet (46875).
-- Build 15595 starts the quest from the item. Randal only handles the turn-in.
DELETE FROM `disables` WHERE `sourceType` = 1 AND `entry` = 14079;
DELETE FROM `creature_questender` WHERE `id` = 4732 AND `quest` = 14079;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (4732, 14079);
