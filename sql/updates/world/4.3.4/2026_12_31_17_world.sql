-- Hour of Twilight (940). Use the Chromie summoned at the end of Well of Eternity.
DELETE FROM `creature_queststarter` WHERE `id`=57913 AND `quest`=30102;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES (57913,30102);
DELETE FROM `creature_questender` WHERE `id`=54548 AND `quest`=30102;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (54548,30102);
UPDATE `quest_template_addon` SET `PrevQuestID`=30101 WHERE `ID`=30102;
UPDATE `creature_template` SET `KillCredit1`=57854 WHERE `entry`=54938;

-- The missive starts a quest. Keep it separate from the equipment roll, including
-- the second chance on Asira if someone missed the first drop.
UPDATE `creature_loot_template` SET `Chance`=100 WHERE `Entry` IN (54590,54968) AND `Item`=77957;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=1 AND `SourceGroup` IN (54590,54968) AND `SourceEntry`=77957;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(1,54590,77957,9,30103,'Arcurion - Urgent Twilight Missive while escorting Thrall'),
(1,54968,77957,9,30103,'Asira - Urgent Twilight Missive while escorting Thrall');

-- Build 15595 JournalEncounterItem, encounters 322, 342 and 341. Use one
-- mutually exclusive group per boss and two rolls without replacement on the last.
UPDATE `creature_loot_template` SET `Chance`=0, `GroupId`=1
WHERE (`Entry`=54590 AND `Item` IN (72849,72850,72851,72853,72854,76150))
   OR (`Entry`=54968 AND `Item` IN (72855,72856,72857,72859,72860,76151));
DELETE FROM `reference_loot_template` WHERE `Entry`=94000;
INSERT INTO `reference_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`) VALUES
(94000,72861,0,1),(94000,72862,0,1),(94000,72863,0,1),(94000,72864,0,1),
(94000,72865,0,1),(94000,72866,0,1),(94000,72867,0,1),(94000,72868,0,1),
(94000,72869,0,1),(94000,72870,0,1),(94000,72900,0,1),(94000,72901,0,1);
DELETE FROM `creature_loot_template` WHERE `Entry`=54938 AND (`Item` BETWEEN 72861 AND 72870 OR `Item` IN (72900,72901,94000));
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`MaxCount`,`Comment`) VALUES
(54938,94000,94000,100,2,'Archbishop Benedictus - two pieces of equipment');

INSERT INTO `creature_onkill_reward` (`creature_id`,`RewOnKillRepFaction1`,`MaxStanding1`,`RewOnKillRepValue1`,`CurrencyId1`,`CurrencyCount1`) VALUES
(54590,1162,7,250,395,7000),(54968,1162,7,250,395,7000),(54938,1162,7,250,395,7000)
ON DUPLICATE KEY UPDATE `RewOnKillRepFaction1`=1162, `MaxStanding1`=7, `RewOnKillRepValue1`=250, `CurrencyId1`=395, `CurrencyCount1`=7000;

-- Level 87 heroic health. Arcurion uses the class 8 health row (107596).
UPDATE `creature_template` SET `exp`=3 WHERE `entry` IN (54548,55779,54938);
UPDATE `creature_template` SET `HealthModifier`=46.28076 WHERE `entry`=54590;

-- Estimate melee damage using other level 85-87 heroic packs and bosses in this tier.
UPDATE `creature_template` SET `DamageModifier`=CASE
    WHEN `entry` IN (54590,54938) THEN 65
    WHEN `entry`=54968 THEN 75
    WHEN `entry` IN (54632,55112) THEN 35
    WHEN `entry` IN (55563,54646) THEN 6
    ELSE 18 END
WHERE `entry` IN (54590,54938,54968,54555,55559,55563,55106,55107,55109,55111,55112,54632,54633,54686,54646);

-- Scripted paths, ambush points and boss homes must not wander on spawn/reset.
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0 WHERE `map`=940
AND `id` IN (54548,55779,54972,54634,54971,54590,54968,54938,54632,54633,54686);
-- 90102 belongs to the Squirrel Scrubber in Mount Hyjal.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=55549 AND `spell_id`=90102;
