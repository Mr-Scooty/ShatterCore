-- Bastion of Twilight entrance shortcuts. The four corners of the entrance
-- hall become usable once Theralion and Valiona have been defeated.
START TRANSACTION;

-- Keep the complete set of four spawns. The other two surveyed sets overlap it.
DELETE a FROM `creature_addon` a JOIN `creature` c USING (`guid`)
WHERE c.`map`=671 AND c.`id`=51551 AND c.`guid` IN (254242,254243,254244,254261,254262);
DELETE FROM `creature` WHERE `map`=671 AND `id`=51551 AND `guid` IN (254242,254243,254244,254261,254262);

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=671 AND `spawnGroupId`=487;
DELETE FROM `spawn_group` WHERE `groupId`=487 AND `spawnType`=0 AND `spawnId` IN (254314,254315,254316,254317);
DELETE FROM `spawn_group_template` WHERE `groupId`=487 AND `groupName`='Bastion of Twilight - Twilight Portals';
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES (487,'Bastion of Twilight - Twilight Portals',4);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`)
SELECT 487,0,`guid` FROM `creature` WHERE `map`=671 AND `id`=51551 AND `guid` IN (254314,254315,254316,254317);
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES (671,1,8,487,1);

-- 95718 and 95720 already have destinations. Use the dragon chamber entrance
-- (AreaTrigger 6442) for 95717, facing into the room.
DELETE FROM `spell_target_position` WHERE `ID`=95717 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`) VALUES
(95717,0,671,-713.16,-683.66,831.89,3.14159);

-- 86296 belongs to the collapsing exit portals inside the Twilight Realm.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=51551 AND `spell_id` IN (86296,95717,95718,95720);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(51551,95717,3,0),(51551,95718,3,0),(51551,95720,3,0);

-- All four portals use the last cleared room. Conditions on the next boss
-- prevent multiple teleport casts and using a shortcut during a pull.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=51551 AND `SourceEntry` IN (95717,95718,95720);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(18,51551,95717,36,0,0,0,0,'Twilight Portal - Player alive'),
(18,51551,95717,35,1,5,4,0,'Twilight Portal - Within reach'),
(18,51551,95717,13,1,3,2,0,'Twilight Portal - Dragons defeated'),
(18,51551,95717,13,2,3,2,1,'Twilight Portal - Council undefeated'),
(18,51551,95717,13,2,1,2,1,'Twilight Portal - Council idle'),
(18,51551,95718,36,0,0,0,0,'Twilight Portal - Player alive'),
(18,51551,95718,35,1,5,4,0,'Twilight Portal - Within reach'),
(18,51551,95718,13,2,3,2,0,'Twilight Portal - Council defeated'),
(18,51551,95718,13,3,3,2,1,'Twilight Portal - Cho''gall undefeated'),
(18,51551,95718,13,3,1,2,1,'Twilight Portal - Cho''gall idle'),
(18,51551,95720,36,0,0,0,0,'Twilight Portal - Player alive'),
(18,51551,95720,35,1,5,4,0,'Twilight Portal - Within reach'),
(18,51551,95720,13,3,3,2,0,'Twilight Portal - Cho''gall defeated'),
(18,51551,95720,13,4,1,2,1,'Twilight Portal - Sinestra idle');

COMMIT;
