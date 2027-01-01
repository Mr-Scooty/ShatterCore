-- Heroic Cho'gall and Sinestra. Their scripts control lethal damage at transitions.
UPDATE `creature_template` SET `StaticFlags`=`StaticFlags` & ~8 WHERE `entry` IN (50133,45213);

-- Cho'gall drops a separate heroic shoulder token roll for each set of two items.
UPDATE `creature_template` SET `lootid`=`entry` WHERE `entry` IN (50132,50133);
DELETE FROM `creature_loot_template` WHERE `Entry` IN (50132,50133);
DELETE FROM `reference_loot_template` WHERE `Entry` IN (501320,501321);
INSERT INTO `reference_loot_template` (`Entry`,`Item`,`Chance`,`GroupId`) VALUES
(501320,65090,0,1),
(501320,65123,0,1),
(501320,65124,0,1),
(501320,65125,0,1),
(501320,65126,0,1),
(501320,65127,0,1),
(501320,65128,0,1),
(501320,65129,0,1),
(501320,65130,0,1),
(501320,65131,0,1),
(501320,65132,0,1),
(501320,65145,0,1),
(501320,68600,0,1),
(501321,65087,0,1),
(501321,65088,0,1),
(501321,65089,0,1);
INSERT INTO `creature_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`MaxCount`) VALUES
(50132,501320,501320,100,2),
(50132,501321,501321,100,1),
(50133,501320,501320,100,6),
(50133,501321,501321,100,3);

-- Kill credit uses the base entry in both sizes. Valor uses the difficulty template.
UPDATE `instance_encounters` SET `creditEntry`=45213 WHERE `entry`=1083 AND `creditEntry`=49744;
DELETE FROM `creature_onkill_reward` WHERE `creature_id` IN (45213,49744) AND `CurrencyId1`=396;
INSERT INTO `creature_onkill_reward` (`creature_id`,`CurrencyId1`,`CurrencyCount1`) VALUES
(45213,396,3500),
(49744,396,4500);

-- Keep the 25-player health multipliers and models. Supply the missing combat data.
UPDATE `creature_template` SET `difficulty_entry_3`=CASE `entry`
    WHEN 46842 THEN 49989
    WHEN 46277 THEN 49970
    WHEN 48415 THEN 49969
    WHEN 48436 THEN 49967
END WHERE `entry` IN (46842,46277,48415,48436);
UPDATE `creature_template` d JOIN `creature_template` n ON d.`entry`=n.`difficulty_entry_3` SET
    d.`minlevel`=n.`minlevel`, d.`maxlevel`=n.`maxlevel`, d.`exp`=n.`exp`, d.`faction`=n.`faction`,
    d.`rank`=n.`rank`, d.`unit_class`=n.`unit_class`, d.`unit_flags`=n.`unit_flags`, d.`unit_flags2`=n.`unit_flags2`,
    d.`type`=n.`type`, d.`type_flags`=n.`type_flags`, d.`type_flags2`=n.`type_flags2`,
    d.`speed_walk`=n.`speed_walk`, d.`speed_run`=n.`speed_run`, d.`BaseAttackTime`=n.`BaseAttackTime`,
    d.`mechanic_immune_mask`=n.`mechanic_immune_mask`, d.`spell_school_immune_mask`=n.`spell_school_immune_mask`,
    d.`flags_extra`=n.`flags_extra`, d.`StaticFlags`=n.`StaticFlags`, d.`StaticFlags2`=n.`StaticFlags2`,
    d.`StaticFlags3`=n.`StaticFlags3`, d.`StaticFlags4`=n.`StaticFlags4`, d.`StaticFlags5`=n.`StaticFlags5`
WHERE n.`entry` IN (45213,46842,46277,48415,48436);
UPDATE `creature_template` SET `RegenHealth`=0 WHERE `entry` IN (45213,49744,46277,49970,46842,49989);
DELETE FROM `spell_script_names` WHERE `spell_id`=92941 AND `ScriptName`='spell_calen_pyrrhic_focus';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (92941,'spell_calen_pyrrhic_focus');

-- The client spells have room-wide search radii. Limit the hits to the beam and pools.
DELETE FROM `spell_script_names` WHERE (`spell_id` IN (92852,92954) AND `ScriptName`='spell_sinestra_twilight_slicer')
    OR (`spell_id` IN (88146,92950) AND `ScriptName`='spell_sinestra_twilight_essence');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(92852,'spell_sinestra_twilight_slicer'),
(92954,'spell_sinestra_twilight_slicer'),
(88146,'spell_sinestra_twilight_essence'),
(92950,'spell_sinestra_twilight_essence');

-- Calen activates his dome only during Extinction.
UPDATE `creature_template_addon` SET `auras`=NULL WHERE `entry`=46277 AND `auras`='87229';
UPDATE `creature_addon` SET `auras`=NULL WHERE (`guid`=254321 AND `auras`='87229') OR (`guid`=9000201 AND `auras`='95791');

-- Call Flames controls the path to the eggs. The permanent stalkers must start idle.
UPDATE `creature_template_addon` SET `auras`=NULL WHERE `entry`=51629 AND `auras`='95823';
UPDATE `creature_addon` a JOIN `creature` c ON c.`guid`=a.`guid` SET a.`auras`=NULL
WHERE c.`map`=671 AND c.`id`=51629 AND a.`auras`='95823';

-- Match the English yell used by the 4.3.4 boss mods to time the egg warning.
UPDATE `creature_text` SET `Text`=REPLACE(`Text`,'? Fool!','?  Fool!') WHERE `CreatureID`=45213 AND `GroupID`=3;

-- Only populate the lair after Cho'gall. Honor a completed Sinestra lockout on reload.
DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=671 AND `spawnGroupId`=491;
DELETE FROM `spawn_group` WHERE `groupId`=491 AND `spawnType`=0 AND `spawnId` IN
    (SELECT `guid` FROM `creature` WHERE `map`=671 AND `id` IN (45213,46277,46842,46834,46835,48052,51608,51629));
DELETE FROM `spawn_group_template` WHERE `groupId`=491 AND `groupName`='Bastion of Twilight - Sinestra';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES (491,'Bastion of Twilight - Sinestra',4);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`)
SELECT 491,0,`guid` FROM `creature` WHERE `map`=671 AND `spawnMask`=12 AND `id` IN (45213,46277,46842,46834,46835,48052,51608,51629);
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(671,3,8,491,1),
(671,4,8,491,2);

-- I Can't Hear You Over the Sound of How Awesome I Am
DELETE FROM `world_state` WHERE `ID`=5620;
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`Comment`) VALUES
(5620,0,'671','Bastion of Twilight - Sinestra first attempt or no-deaths criterion failed');
