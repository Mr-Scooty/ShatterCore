-- Eastern Hospitality. Before the shooting, the guests on the terrace
-- and the guests inside the hostel should be in the same phase.
UPDATE `creature` SET `PhaseId`=313 WHERE `id` IN (47176,47185,47187,47189,47461,47472,47514,47698) AND `areaId` IN (5602,5700) AND `PhaseId`=169;
DELETE FROM `creature` WHERE `guid`=9100075 AND `id`=47159;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100075,47159,1,5034,5602,532,-10675.3,929.936,26.3194,3.73246,60);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=14 AND `SourceGroup`=12213 AND `SourceEntry`=17166;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(14,12213,17166,8,27926,0,'Commander Schnottz - Introduce the final obelisk after Eastern Hospitality'),
(14,12213,17166,8,27950,1,'Commander Schnottz - Before the death of Gobbles');

-- Movement in the second work shift is copied from the first. This
-- particular worker is stationary and has no path in either shift.
UPDATE `creature` SET `MovementType`=0 WHERE `guid`=259676 AND `id`=47690;
UPDATE `creature_addon` SET `waypointPathId`=0 WHERE `guid`=259676 AND `waypointPathId`=2665450;

-- The Desert Fox. Preserve the existing running route and capture
-- spell. Only a nearby quest participant can collect the fox.
UPDATE `creature` SET `spawntimesecs`=5 WHERE `guid`=266473 AND `id`=47201;
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=18 AND `SourceGroup`=47201 AND `SourceEntry`=87961) OR
    (`SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=47201);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(18,47201,87961,9,27939,0,0,'Desert Fox - Require The Desert Fox in progress'),
(22,1,47201,35,1,8,4,'Desert Fox - Capture at close range');
-- 87962 requires the Shriveled Oasis. Use the equivalent unrestricted
-- aura vision for the part of the route in Cradle of the Ancients.
DELETE FROM `spell_area` WHERE `spell` IN (74968,87962) AND `quest_start`=27939;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(87962,5605,27939,8,3),(74968,5596,27939,8,3);

-- Dirty Birds. Use the same tap check as the two other Uldum kill offers.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=87965;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,1,87965,31,4,'Launch Dirty Birds - Target players');
DELETE FROM `spell_script_names` WHERE `spell_id` IN (84437,85968,87965) AND `ScriptName` IN ('spell_gen_launch_quest','spell_uldum_launch_kill_quest');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(84437,'spell_gen_launch_quest'),(85968,'spell_gen_launch_quest'),(87965,'spell_gen_launch_quest');
