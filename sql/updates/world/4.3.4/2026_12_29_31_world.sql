-- Ward of the Worldbreaker and the rupture wind-up both need handlers.
DELETE FROM `spell_script_names` WHERE (`spell_id`=89942 AND `ScriptName`='spell_uldum_ward_of_the_worldbreaker') OR (`spell_id`=90078 AND `ScriptName`='spell_uldum_myzerian_rupture_line');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(89942,'spell_uldum_ward_of_the_worldbreaker'),
(90078,'spell_uldum_myzerian_rupture_line');

-- Keep the existing melee, fire spit, tail sweep and rupture timers.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (48428,48444) AND `source_type`=0 AND `id`=4;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(48428,0,4,0,9000,11000,18000,22000,11,90073,1,'Myzerian - In Combat - Cast Blast Wave'),
(48444,0,4,0,9000,11000,18000,22000,11,90073,1,'Myzerian - In Combat - Cast Blast Wave');

-- Only the two stages before the explosion have Ward of the Worldbreaker.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_warded_myzerian' WHERE `entry` IN (48374,48444);
UPDATE `creature_template` SET `mechanic_immune_mask`=`mechanic_immune_mask`|2048 WHERE `entry`=48444;
UPDATE `creature_addon` SET `visibilityDistanceType`=4 WHERE `guid` IN (9100202,9100203);

-- Myzerian surveys the dig in his human guise before the alert.
UPDATE `creature` SET `MovementType`=2 WHERE `guid`=264436 AND `id`=48374;
DELETE FROM `creature_addon` WHERE `guid`=264436;
INSERT INTO `creature_addon` (`guid`,`waypointPathId`,`visibilityDistanceType`,`auras`) VALUES
(264436,2644360,3,'89942');
DELETE FROM `waypoint_data` WHERE `id`=2644360;
INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`,`delay`) VALUES
(2644360,1,-8924,-32,141.12,0),
(2644360,2,-8894,-4,141.12,3500),
(2644360,3,-8882,40,141.12,0),
(2644360,4,-8914,72,141.12,0),
(2644360,5,-8966,82,141.12,4500),
(2644360,6,-9008,80,141.12,0),
(2644360,7,-9044,54,141.12,0),
(2644360,8,-9066,10,141.12,4000),
(2644360,9,-9060,-40,141.12,0),
(2644360,10,-9026,-72,141.12,0),
(2644360,11,-8974,-70,141.12,3500),
(2644360,12,-8951.17,-60.08,141.17,0);
