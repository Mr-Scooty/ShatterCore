-- After the Fall. Place the remaining heads at their 4.3.4 objective
-- coordinates at the same height above the floor as the northern head.
DELETE FROM `creature_loot_template` WHERE `Entry`=46126 AND `Item`=61976;
UPDATE `creature_template` SET `lootid`=0 WHERE `entry`=46126 AND `lootid`=46126;
DELETE FROM `gameobject_addon` WHERE `guid` BETWEEN 9100044 AND 9100050;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 9100044 AND 9100050 AND `id` IN (205887,205886,205884,205883,205885);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100044,205887,1,5034,5431,169,-9120,-1523,-167.02,0.375,0.18640330,0.98247331,60,255,1),
(9100045,205886,1,5034,5431,169,-9187,-1694,-167.02,5.5,0.38166099,-0.92430238,60,255,1),
(9100046,205884,1,5034,5431,169,-9378,-1600,-167.02,3.16,0.99995765,-0.00920354,60,255,1),
(9100047,205883,1,5034,5431,169,-9135,-1480,-170.91,0.375,0.18640330,0.98247331,60,255,1),
(9100048,205885,1,5034,5431,169,-9175,-1680,-170.91,5.5,0.38166099,-0.92430238,60,255,1),
(9100049,205883,1,5034,5431,169,-9380,-1625,-170.91,3.16,0.99995765,-0.00920354,60,255,1),
(9100050,205885,1,5034,5431,169,-9365,-1440,-170.91,2.19912,0.89100769,0.45398821,60,255,1);
UPDATE `gameobject` SET `spawntimesecs`=60 WHERE `guid`=205954 AND `id`=205889;
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`)
SELECT `guid`,18,100 FROM `gameobject` WHERE `guid` BETWEEN 9100044 AND 9100050 AND `id` IN (205887,205886,205884,205883,205885);

-- Just a Fancy Cockroach. Match the eleven existing turquoise scarabs
-- around the North Star with a swarm at each of the other statues.
DELETE FROM `creature` WHERE `guid` BETWEEN 9100044 AND 9100070 AND `id` IN (46127,46128,46129);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(9100044,46127,1,5034,5431,169,-9140,-1690,-170.91,0.28180,120,4,1),
(9100045,46127,1,5034,5431,169,-9155,-1675,-170.91,1.15580,120,4,1),
(9100046,46127,1,5034,5431,169,-9175,-1705,-169.259,2.02980,120,4,1),
(9100047,46127,1,5034,5431,169,-9170,-1660,-170.834,2.90380,120,4,1),
(9100048,46127,1,5034,5431,169,-9205,-1710,-169.255,3.77780,120,4,1),
(9100049,46127,1,5034,5431,169,-9160,-1635,-170.91,4.65180,120,4,1),
(9100050,46127,1,5034,5431,169,-9150,-1715,-169.212,5.52580,120,4,1),
(9100051,46127,1,5034,5431,169,-9210,-1645,-170.257,0.11661,120,4,1),
(9100052,46127,1,5034,5431,169,-9140,-1640,-170.91,0.99061,120,4,1),
(9100053,46128,1,5034,5431,169,-9405,-1635,-170.91,1.86461,120,4,1),
(9100054,46128,1,5034,5431,169,-9365,-1635,-170.91,2.73861,120,4,1),
(9100055,46128,1,5034,5431,169,-9405,-1590,-170.91,3.61261,120,4,1),
(9100056,46128,1,5034,5431,169,-9370,-1570,-170.91,4.48661,120,4,1),
(9100057,46128,1,5034,5431,169,-9345,-1635,-172.318,5.36061,120,4,1),
(9100058,46128,1,5034,5431,169,-9390,-1575,-170.91,6.23461,120,4,1),
(9100059,46128,1,5034,5431,169,-9340,-1570,-172.56,0.82543,120,4,1),
(9100060,46128,1,5034,5431,169,-9360,-1585,-170.91,1.69943,120,4,1),
(9100061,46129,1,5034,5431,169,-9135,-1505,-170.91,2.57343,120,4,1),
(9100062,46129,1,5034,5431,169,-9115,-1495,-170.91,3.44743,120,4,1),
(9100063,46129,1,5034,5431,169,-9100,-1525,-169.201,4.32143,120,4,1),
(9100064,46129,1,5034,5431,169,-9115,-1550,-170.91,5.19543,120,4,1),
(9100065,46129,1,5034,5431,169,-9140,-1545,-170.91,6.06943,120,4,1),
(9100066,46129,1,5034,5431,169,-9155,-1515,-170.91,0.66024,120,4,1),
(9100067,46129,1,5034,5431,169,-9160,-1495,-170.91,1.53424,120,4,1),
(9100068,46129,1,5034,5431,169,-9130,-1475,-170.91,2.40824,120,4,1),
(9100069,46129,1,5034,5431,169,-9120,-1460,-170.91,3.28224,120,4,1),
(9100070,46129,1,5034,5431,169,-9110,-1470,-169.868,4.15624,120,4,1);
UPDATE `creature` SET `spawntimesecs`=120,`wander_distance`=4,`MovementType`=1 WHERE `id` IN (46126,46127,46128,46129) AND `map`=1 AND `zoneId`=5034;
-- The quest reward casts Cancel See Invis 11. Do not reapply it on re-entry.
UPDATE `spell_area` SET `quest_end`=27627,`quest_end_status`=11 WHERE `area`=5431 AND `spell`=85967 AND `quest_start`=27431;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (46126,46127,46128,46129) AND `source_type`=0 AND `id`=3;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
SELECT `entry`,0,3,6,11,85968,2,1,CONCAT(`name`,' - On death - Launch Just a Fancy Cockroach')
FROM `creature_template` WHERE `entry` IN (46126,46127,46128,46129);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=85968;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,1,85968,31,4,'Launch Just a Fancy Cockroach - Target players');
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_launch_hyena_quest','spell_uldum_launch_kill_quest');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(84437,'spell_uldum_launch_kill_quest'),(85968,'spell_uldum_launch_kill_quest');
