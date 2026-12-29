-- Grim Batol (normal) - the three ledge spawns duplicate the first wave
-- summoned by General Umbriss and remain on the cliffs after his death.
UPDATE `creature` SET `spawnMask` = 2
WHERE `guid` IN (340012, 340013, 340014) AND `id` = 45467 AND `map` = 670 AND `spawnMask` = 3;
