-- Keep the same questgiver when The King's Observatory (14466) changes
-- the player's phase and opens the turn-in for Alas, Gilneas! (14467).
-- PhaseXPhaseGroup.dbc group 432 covers the manor phases 183 through 186.
UPDATE `creature` SET `PhaseId` = 0, `PhaseGroup` = 432 WHERE `guid` = 256017 AND `id` = 36743 AND `map` = 654;
DELETE FROM `creature` WHERE `guid` = 9000510 AND `id` = 36743 AND `map` = 654;
