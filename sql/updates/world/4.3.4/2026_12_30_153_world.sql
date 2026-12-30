-- Vigorous VanCleef Vindicator opens with Noxious Concoction in this instance.
DELETE FROM `world_state` WHERE `ID` = 5743;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(5743, 1, '36', 'Deadmines - Vanessa VanCleef - Vigorous VanCleef Vindicator');

-- The magma trap and rope anchors belong to the heroic finale.
UPDATE `creature` SET `spawnMask` = 2 WHERE `map` = 36 AND ((`id` = 49454 AND `guid` = 376212)
    OR (`id` = 51624 AND `guid` = 376149) OR (`id` = 49552 AND `guid` BETWEEN 376151 AND 376155));
