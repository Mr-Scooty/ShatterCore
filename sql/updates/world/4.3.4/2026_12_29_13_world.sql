-- That Gleam in his Eye. Use the positions of the corresponding actors in
-- the Tailgunner sequence. Entry 47051 belongs to the personal scene.
DELETE FROM `creature` WHERE (`guid`=338446 AND `id`=47051) OR (`guid` IN (9100072,9100073) AND `id` IN (46978,46976));
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100072,46978,1,5034,5597,169,0,-10386.4,-282.365,336.596,3.565,60),
(9100073,46976,1,5034,5597,169,1,-10389.9,-274.941,336.596,1.22,60);
UPDATE `creature` SET `position_x`=-10388.2,`position_y`=-283.177,`position_z`=336.596,`orientation`=0.424 WHERE `guid`=338445 AND `id`=46980;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_airfield_brawl' WHERE `entry`=46978;
UPDATE `creature_template` SET `AIName`='PassiveAI' WHERE `entry` IN (46976,46980);
UPDATE `creature_template_addon` SET `auras`='49414' WHERE `entry` IN (46978,46980);
UPDATE `creature_template_addon` SET `auras`='49414 29266' WHERE `entry`=46976;

DELETE FROM `gameobject_addon` WHERE `guid`=9100053;
DELETE FROM `gameobject` WHERE `guid`=9100053 AND `id`=206507;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100053,206507,1,5034,5597,169,-10384,-302.073,335.127,2.356194,0.92388,0.382683,60,255,1);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (9100053,7,1);

-- After takeoff the boots and pools of blood already at the site replace the brawl.
DELETE FROM `spell_area` WHERE `area`=5597 AND `spell` IN (89366,92046);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(89366,5597,27905,41,3),
(92046,5597,27905,66,3);

-- December 2010 hotfix. The optional book becomes available after Do the
-- Honors and is no longer useful once Eastern Hospitality is underway.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=1 AND `SourceGroup`=46993 AND `SourceEntry`=62768;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(1,46993,62768,8,27669,'Efficient Excavations - Require Do the Honors rewarded'),
(1,46993,62768,14,27926,'Efficient Excavations - Require Eastern Hospitality not yet taken');
