-- Bastion of Twilight normal, build 15595. Reference MaxCount is the number of rolls.
-- The siblings each have loot, so split the five 25-player drops between them.
START TRANSACTION;

UPDATE `creature_loot_template` SET `MaxCount`=5
WHERE (`Entry`=46209 AND `Reference`=446000) OR (`Entry`=49619 AND `Reference`=437350);
UPDATE `creature_loot_template` SET `MaxCount`=2 WHERE `Entry`=49903 AND `Reference`=459920;

-- JournalEncounterItem 167: roll equipment separately from the class shoulder tokens.
UPDATE `creature_template` SET `lootid`=`entry` WHERE `entry` IN (43324,50131);
DELETE FROM `creature_loot_template` WHERE `Entry` IN (43324,50131);
DELETE FROM `reference_loot_template` WHERE `Entry` IN (433240,433241);
INSERT INTO `reference_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`) VALUES
(433240,59330,0,1),
(433240,59485,0,1),
(433240,59486,0,1),
(433240,59487,0,1),
(433240,59490,0,1),
(433240,59494,0,1),
(433240,59495,0,1),
(433240,59497,0,1),
(433240,59498,0,1),
(433240,59499,0,1),
(433240,59500,0,1),
(433240,59501,0,1),
(433240,63680,0,1),
(433241,64314,0,1),
(433241,64315,0,1),
(433241,64316,0,1);

INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`MaxCount`) VALUES
(43324,433240,433240,100,2),
(43324,433241,433241,100,1),
(50131,433240,433240,100,5),
(50131,433241,433241,100,3);

COMMIT;
