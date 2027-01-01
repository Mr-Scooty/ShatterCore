-- Baradin Hold. The 151 items on each base entry match JournalEncounterItem
-- for encounters 140 and 339. Roll one item per group draw, as for Argaloth.
START TRANSACTION;

INSERT INTO `reference_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`)
SELECT `Entry` * 10,`Item`,0,1 FROM `creature_loot_template`
WHERE `Entry` IN (52363,55869) AND `Reference`=0;

DELETE FROM `creature_loot_template` WHERE `Entry` IN (52363,54229,55869,57270);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`MaxCount`) VALUES
(52363,523630,523630,100,2),
(54229,523630,523630,100,6),
(55869,558690,558690,100,2),
(57270,558690,558690,100,6);

UPDATE `creature_template` SET `lootid`=`entry` WHERE `entry` IN (52363,54229,55869,57270);
UPDATE `creature_template` SET `lootid`=56350 WHERE `entry`=57989;

-- Replace default level-based melee with estimates scaled from Argaloth
-- and other normal raid elites. Preserve any locally tuned multipliers.
UPDATE `creature_template` SET `DamageModifier`=75 WHERE `entry` IN (52363,54229) AND `DamageModifier`=1;
UPDATE `creature_template` SET `DamageModifier`=85 WHERE `entry` IN (55869,57270) AND `DamageModifier`=1;
UPDATE `creature_template` SET `DamageModifier`=45 WHERE `entry` IN (56350,57989) AND `DamageModifier`=1;

COMMIT;
