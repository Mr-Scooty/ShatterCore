-- Easy Money. The packet captures in sql/updates/WIP use the old creature schema
-- and an occupied GUID block. Only the seven Tanaris spawns belong there.
SET @CGUID := 9100000;
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID AND @CGUID+7 AND `id` IN (46521,46532,46524,46519,46517,44833,46516,46873);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `VerifiedBuild`) VALUES
(@CGUID+0, 46521, 1, 440, 980, 1, 169, 0, 0, 0, -8919.38, -2294.04, 9.048013, 1.797689, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Samir's Camel
(@CGUID+1, 46532, 1, 440, 980, 1, 169, 0, 0, 0, -8939.34, -2274.2, 8.972433, 1.570796, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Adarrah's Camel
(@CGUID+2, 46524, 1, 440, 980, 1, 169, 0, 0, 0, -8917.41, -2282.13, 8.967353, 1.919862, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Mack's Camel
(@CGUID+3, 46519, 1, 440, 980, 1, 169, 0, 0, 0, -8938.73, -2287.42, 9.057663, 1.413717, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Budd's Camel
(@CGUID+4, 46517, 1, 440, 980, 1, 169, 0, 0, 0, -8929.95, -2265.47, 8.960593, 1.396263, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Lady Humps
(@CGUID+5, 44833, 1, 440, 980, 1, 169, 0, 0, 0, -8920.7, -2261.42, 8.960933, 5.846853, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Adarrah
(@CGUID+6, 46516, 1, 440, 980, 1, 169, 0, 0, 0, -8929.7, -2285.64, 8.995103, 1.58825, 120, 0, 0, 0, 0, 0, 0, 0, 0, 15595), -- Uldum Caravan Harness
(@CGUID+7, 46873, 1, 5034, 5599, 1, 169, 0, 0, 0, -10995, -1258.1, 13.3259, 1.57, 120, 0, 0, 1, 0, 0, 0, 0, 0, 15595); -- Adarrah in the cage

UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=46517;
UPDATE `creature_template` SET `VehicleId`=1203, `flags_extra`=`flags_extra`|128, `ScriptName`='npc_uldum_caravan_camera' WHERE `entry`=46557;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (46661,46674);
UPDATE `creature_template` SET `VehicleId`= 1202 WHERE `entry`= 46543;
UPDATE `creature_template` SET `VehicleId`= 1201 WHERE `entry`= 46540;
UPDATE `creature_template` SET `VehicleId`= 1200 WHERE `entry`= 46538;
UPDATE `creature_template` SET `VehicleId`= 1198 WHERE `entry`= 46596;
UPDATE `creature_template` SET `VehicleId`= 1205 WHERE `entry`= 46546;
UPDATE `creature_template` SET `VehicleId`=1208 WHERE `entry`=46679;
-- Movement
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (46557, 46661, 46674);
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`) VALUES
(46557, 0, 0, 1, 0),
(46661, 0, 0, 1, 0),
(46674, 0, 0, 1, 0);

-- The parked caravan has permanent passengers. The moving caravan and its
-- passengers are private summons tracked by the camera.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (46521, 46524, 46519, 46516, 46517);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(46521, 46598, 1, 1),
(46524, 46598, 1, 1),
(46519, 46598, 1, 1),
(46516, 46598, 1, 1),
(46517, 86750, 3, 1);

DELETE FROM `vehicle_template_accessory` WHERE `entry` IN (46516, 46519, 46521, 46524);
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
-- Uldum Caravan Harness
(46516, 46529, 4, 1, 'Uldum Caravan Harness - Kurzel', 8, 0), -- Uldum Caravan Harness - Kurzel
(46516, 46514, 3, 1, 'Uldum Caravan Harness - Domesticated Kodo', 8, 0), -- Uldum Caravan Harness - Domesticated Kodo
(46516, 46528, 2, 1, 'Uldum Caravan Harness - Tanzar', 8, 0), -- Uldum Caravan Harness - Tanzar
(46516, 46525, 0, 1, 'Uldum Caravan Harness - Turgore', 8, 0), -- Uldum Caravan Harness - Turgore
(46516, 46530, 5, 1, 'Uldum Caravan Harness - Harkor', 8, 0), -- Uldum Caravan Harness - Harkor
-- Budd's Camel
(46519, 46520, 0, 1, 'Budd\'s Camel - Budd', 8, 0), -- Budd's Camel - Budd
-- Samir's Camel
(46521, 46522, 0, 1, 'Samir\'s Camel - Samir', 8, 0), -- Samir's Camel - Samir
-- Mack's Camel
(46524, 46523, 0, 1, 'Mack\'s Camel - Mack', 8, 0); -- Mack's Camel - Mack

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=46517 AND `SourceEntry`=86750;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,46517,86750,9,27003,'Lady Humps - Board the caravan during Easy Money');
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_caravan_prep';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (86750,'spell_uldum_caravan_prep');

-- Only one Adarrah should be visible, even if another player opens the cage.
UPDATE `creature_template_addon` SET `auras`='85549' WHERE `entry`=46517;
UPDATE `creature_template_addon` SET `auras`='49414' WHERE `entry`=46873;
UPDATE `creature_addon` SET `auras`='49415' WHERE `guid`=265986;
UPDATE `creature_template_addon` SET `auras`='49415' WHERE `entry`=48028;
DELETE FROM `spell_area` WHERE (`area`=980 AND `spell`=89270 AND `quest_start`=27003)
    OR (`area`=5599 AND `spell` IN (49416,49417) AND `quest_start`=27003);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`,`flags`) VALUES
(89270,980,27003,8,0,0,3),
(49416,5599,27003,2,0,0,3),
(49417,5599,27003,64,28112,9,3);

DELETE FROM `creature_text` WHERE `CreatureID` IN (46533, 46539, 46680, 46720, 46777);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(46533, 0, 0, 'No, no, silly $r...', 12, 0, 100, 11, 0, 0, 46688, 'Adarrah to Player'),
(46533, 1, 0, 'No one rides the Lady!', 12, 0, 100, 274, 0, 0, 46689, 'Adarrah to Player'),
(46539, 0, 0, 'Ahoy!', 12, 0, 100, 70, 0, 21174, 46715, 'Budd to Cloned Image'),
(46680, 0, 0, 'Attack!', 14, 0, 100, 53, 0, 18260, 46761, 'Sultan Oogah to Skarf'),
(46720, 0, 0, 'How many coconuts can we get for the ugly one?', 12, 0, 100, 396, 0, 18259, 46774, 'Pygmy Ambusher to Uldum Camera Bunny 04'),
(46777, 0, 0, 'THREE? He woulda paid five, easy... Dummy!', 12, 0, 100, 0, 0, 18259, 46839, 'Pygmy Ambusher to Pygmy Ambusher');

-- Spline Chains
DELETE FROM `script_spline_chain_waypoints` WHERE `entry` IN (46557, 46661, 46674);
INSERT INTO `script_spline_chain_waypoints` (`entry`, `chainId`, `splineId`, `wpId`, `x`, `y`, `z`) VALUES
(46557, 1, 0, 0, -8919,    -2272.5,  12.87063),
(46557, 1, 0, 1, -8922.04, -2274.03, 14.4508),
(46557, 1, 0, 2, -8915.17, -2282.37, 21.0023),
--
(46557, 1, 1, 0, -8915.17, -2282.37, 21.0023),
(46557, 1, 1, 1, -8921.55, -2291.59, 18.5897),
(46557, 1, 1, 2, -8928.08, -2291.1,  16.9801),
(46557, 1, 1, 3, -8932.17, -2279.79, 14.2697),
(46557, 1, 1, 4, -8933.72, -2263.06, 12.12),
--
(46557, 2, 0, 0, -8933.72, -2263.06, 12.12),
(46557, 2, 0, 1, -8928.93, -2256.39, 14.834),
(46557, 2, 0, 2, -8929.32, -2252.51, 22.9079),
--
(46557, 3, 0, 0, -8892.82, -1759.05, 270),
(46557, 3, 0, 1, -8893.39, -1756.05, 224.915),
(46557, 3, 0, 2, -8910.17, -1763.45, 174.896),
(46557, 3, 0, 3, -8927.54, -1768.3, 137.2482),
--
(46557, 4, 0, 0, -8927.54,  -1768.3,   137.2482),
(46557, 4, 0, 1, -8957.792, -1700.462, 114.447),
(46557, 4, 0, 2, -8966.18,  -1677.19,  106.987),
--
(46557, 5, 0, 0, -8966.18, -1677.19, 106.987),
(46557, 5, 0, 1, -8952.70, -1671.49, 108.556),
(46557, 5, 0, 2, -8930.17, -1677.51, 124.105),
(46557, 5, 0, 3, -8908.42, -1672.84, 133.820),
(46557, 5, 0, 4, -8894.90, -1646.28, 134.988),
(46557, 5, 0, 5, -8896.54, -1624.27, 129.188),
(46557, 5, 0, 6, -8912.56, -1603.82, 130.583),
(46557, 5, 0, 7, -8929.97, -1592.75, 126.827),
(46557, 5, 0, 8, -8947.90, -1586.34, 119.108),
(46557, 5, 0, 9, -8966.19, -1586.85, 99.3789),
--
(46661, 1, 0, 0, -8954,    -2188,   10.96293),
(46661, 1, 0, 1, -8951.25, -2174.06, 17.2353),
(46661, 1, 0, 2, -8943.43, -2161.06, 54.8142),
--
(46674, 1, 0, 0, -8888,    -1631,    278.0833),
(46674, 1, 0, 1, -8889.82, -1654,    269.947),
(46674, 1, 0, 2, -8902.86, -1655.57, 245.528),
(46674, 1, 0, 3, -8937.08, -1666.77, 184.786),
(46674, 1, 0, 4, -8948.27, -1692.13, 129.785),
(46674, 1, 0, 5, -8954.04, -1717.66, 114.423),
(46674, 1, 0, 6, -8957.57, -1734.65, 110.775);

DELETE FROM `script_spline_chain_meta` WHERE `entry` IN (46557, 46661, 46674);
INSERT INTO `script_spline_chain_meta` (`entry`, `chainId`, `splineId`, `expectedDuration`, `msUntilNext`, `velocity`) VALUES
(46557, 1, 0, 6556, 6556, 2.5),
(46557, 1, 1, 15828, 0, 3),
(46557, 2, 0, 7047, 0, 2.5),
(46557, 3, 0, 11685, 0, 12),
(46557, 4, 0, 16567, 0, 6.25),
(46557, 5, 0, 10710, 0, 20),
(46661, 1, 0, 7008, 0, 8),
(46674, 1, 0, 11627, 0, 20);
