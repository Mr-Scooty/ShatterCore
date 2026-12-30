-- This Can Only Mean One Thing... requires the arrival objective.
-- Finkle's Mole Machine (92160) lands in the 4.3.4 trigger at Blackrock Mountain.
DELETE FROM `areatrigger_involvedrelation` WHERE `id`=6587;
INSERT INTO `areatrigger_involvedrelation` (`id`,`quest`) VALUES (6587,28732);
