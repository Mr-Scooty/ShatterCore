-- Zul'Aman - the raid loot pools on the Amani still gave Netherweave,
-- Outland equipment, and Knothide Leather on heroic.
-- Keep the individual Hex Stick rates. Only the scouts were missing theirs.
DELETE FROM `creature_loot_template` WHERE `Entry` IN (23542,23580,23581,23582,23586,23596,23597,23774,24059,24065,24179,24180,24374,24549)
AND (`Item`<>33865 OR `Entry`=23586);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`Comment`) VALUES
(23586,33865,43,'Amani''shi Scout - Amani Hex Stick');

-- Use the same supplies as the Zandalari Juggernauts already in this dungeon.
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`MinCount`,`MaxCount`)
SELECT t.`entry`, l.`Item`, l.`Chance`, l.`MinCount`, l.`MaxCount`
FROM `creature_template` t CROSS JOIN `creature_loot_template` l
WHERE t.`entry` IN (23542,23580,23581,23582,23586,23596,23597,23774,24059,24065,24179,24180,24374,24549)
AND l.`Entry`=52956 AND l.`Item` IN (53010,58256,58268,68197,68198);

-- Rare 353 BoE zone drops. The individual drop rates are estimates.
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`,`Comment`)
SELECT t.`entry`, z.`Item`, 0.05, 1, 'Zul''Aman - heroic zone drop'
FROM `creature_template` t CROSS JOIN
(SELECT 69797 AS `Item` UNION ALL SELECT 69798 UNION ALL SELECT 69799 UNION ALL SELECT 69801) z
WHERE t.`entry` IN (23542,23580,23581,23582,23586,23596,23597,23774,24059,24065,24179,24180,24374,24549);

-- Use Cataclysm beast loot and Savage Leather. Keep the raid's shared
-- skinning templates intact for the other creatures using them.
DELETE FROM `creature_loot_template` WHERE `Entry` IN (23584,23834,24043,24047,24064,24530);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Chance`,`MinCount`,`MaxCount`)
SELECT t.`entry`, l.`Item`, l.`Chance`, l.`MinCount`, l.`MaxCount`
FROM `creature_template` t JOIN `creature_loot_template` l ON l.`Entry`=IF(t.`entry` IN (23834,24047),51675,45353)
WHERE t.`entry` IN (23584,23834,24043,24047,24064,24530) AND l.`Item` IN (60576,60577,62270,62271,62778,62784)
AND (t.`entry`<>23834 OR l.`Item`<>62784);

DELETE FROM `skinning_loot_template` WHERE `Entry`=24047;
INSERT INTO `skinning_loot_template` (`Entry`,`Item`,`Chance`,`MinCount`,`MaxCount`) VALUES
(24047,52976,100,1,6), -- Savage Leather
(24047,67495,3,1,1); -- Strange Bloated Stomach
UPDATE `creature_template` SET `skinloot`=24047 WHERE `entry` IN (23584,23834,24043,24047,24064,24530);
