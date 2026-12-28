-- Three if by Air. The stored coordinates are in the temple courtyard
-- on Kalimdor. The three credit entries correspond to north, west, south.
UPDATE `spell_target_position` SET `MapID`=1 WHERE `ID` BETWEEN 94538 AND 94541 AND `EffectIndex`=0 AND `MapID`=0;
UPDATE `spell_area` SET `quest_end_status`=9 WHERE `spell`=91952 AND `area`=5669 AND `quest_end`=28622;
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry` IN (49211,49215,49216);
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry`=49227;
UPDATE `creature_template_addon` SET `auras`='83305 91758' WHERE `entry`=49211;
UPDATE `creature_template_addon` SET `auras`='83323 91758' WHERE `entry`=49215;
UPDATE `creature_template_addon` SET `auras`='84020 91758' WHERE `entry`=49216;

DELETE FROM `creature_addon` WHERE `guid` BETWEEN 9100220 AND 9100222;
DELETE FROM `creature` WHERE `guid` BETWEEN 9100217 AND 9100222 AND `id` IN (49211,49215,49216,49227);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 9100217+(`ID`-94539),CASE `ID` WHEN 94539 THEN 49211 WHEN 94540 THEN 49215 ELSE 49216 END,1,5034,5669,390,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,60
FROM `spell_target_position` WHERE `ID` BETWEEN 94539 AND 94541 AND `EffectIndex`=0
UNION ALL
SELECT 9100220+(`ID`-94539),49227,1,5034,5669,390,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,60
FROM `spell_target_position` WHERE `ID` BETWEEN 94539 AND 94541 AND `EffectIndex`=0;
INSERT INTO `creature_addon` (`guid`,`auras`) VALUES
(9100220,'83080'),(9100221,'84667'),(9100222,'90442');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (49211,49215,49216) AND `spell_id`=91957;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(49211,91957,1,0),(49215,91957,1,0),(49216,91957,1,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (49211,49215,49216) AND `SourceEntry`=91957;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=91957;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(18,49211,91957,0,9,28622,0,'Signal Flare - Three if by Air'),
(18,49215,91957,0,9,28622,0,'Signal Flare - Three if by Air'),
(18,49216,91957,0,9,28622,0,'Signal Flare - Three if by Air'),
(13,1,91957,0,31,3,49211,'Ping Signal Flare - North'),
(13,1,91957,1,31,3,49215,'Ping Signal Flare - West'),
(13,1,91957,2,31,3,49216,'Ping Signal Flare - South');
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_place_signal_flare','spell_uldum_see_flare_sites');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(91957,'spell_uldum_place_signal_flare'),(91952,'spell_uldum_see_flare_sites');

-- Arrival at the Cradle of the Ancients. Use the first pair of NPCs
-- until Brann opens the coffer.
UPDATE `creature_template` SET `VehicleId`=1515,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_three_if_by_air' WHERE `entry`=50394;
UPDATE `creature_template` SET `VehicleId`=581 WHERE `entry`=50686;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry`=51228;
DELETE FROM `spell_target_position` WHERE `ID`=94546 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`) VALUES
(94546,0,1,-10812,-338,5.03,0.46);
DELETE FROM `creature` WHERE `guid` IN (9100223,9100224) AND `id` IN (49247,49248);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100223,49248,1,5034,5596,367,-10808.7,-336.41,4.84,5.61,60),
(9100224,49247,1,5034,5596,367,-10810.3,-351.29,5.32,0.83,60);
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry` IN (49247,49248);
DELETE FROM `gameobject_addon` WHERE `guid`=9100111;
DELETE FROM `gameobject` WHERE `guid`=9100111 AND `id`=207568;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100111,207568,1,5034,5596,367,-10804.6,-344.26,5.32,3.32,-0.996024,0.089085,60,255,1);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (9100111,13,100);
DELETE FROM `spell_area` WHERE `spell`=92358 AND `area`=5596;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(92358,5596,28622,28633,66,1,3);

-- The coffer stands at a coyote spawn. Keep the hand-in in the client's
-- Phased Oasis - Spawns phase without moving the animal for earlier quests.
DELETE FROM `phase_area` WHERE `AreaId`=5596 AND `PhaseId`=367;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (5596,367,'Cradle of the Ancients - Arrival');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=367 AND `SourceEntry`=5596;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,367,5596,47,28622,66,'Cradle of the Ancients - Three if by Air complete'),
(26,367,5596,14,28633,0,'Cradle of the Ancients - Before opening the coffer');

-- Keep the temple guardian visible during the cinematic. Vultures are
-- present above both versions of the oasis, including after its renewal.
UPDATE `gameobject` SET `PhaseUseFlags`=1,`PhaseId`=0 WHERE `guid`=206293 AND `id`=207698;
UPDATE `creature` SET `PhaseUseFlags`=2,`PhaseId`=396 WHERE `map`=1 AND `areaId`=5596 AND `id`=47202 AND `PhaseId`=169;
UPDATE `gameobject` SET `PhaseUseFlags`=2,`PhaseId`=396 WHERE `map`=1 AND `areaId`=5596 AND `id`=202752 AND `PhaseId`=169;
