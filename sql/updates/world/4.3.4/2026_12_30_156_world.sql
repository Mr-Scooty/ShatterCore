-- Shadowfang Keep – Silverlaine's spirits and Lupine Spectres use the same ghost visual on both difficulties.
-- Rethilgore's normal addon mistakenly used his creature entry as a spell (Static Charge).
UPDATE `creature_template_addon` SET `auras` = '93853' WHERE `entry` = 50834 AND `auras` = '50834';
INSERT INTO `creature_template_addon` (`entry`,`SheathState`,`visibilityDistanceType`,`auras`) VALUES
(50835,0,3,'93853'),
(50852,0,3,'93853'),
(50924,0,3,'93853'),
(51086,0,3,'93853')
ON DUPLICATE KEY UPDATE `auras` = '93853';
