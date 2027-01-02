-- Normal Baleroc needs the standard raid boss control immunities. Stuns
-- during the 1.5s casts otherwise cancel entire shard and blade cycles.
UPDATE `creature_template` SET `mechanic_immune_mask` = `mechanic_immune_mask` | 650854271
WHERE `entry` IN (53494,53587);
