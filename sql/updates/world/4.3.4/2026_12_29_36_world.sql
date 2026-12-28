-- Pilgrim's Precipice. Use the central gun's spell destination. Match the
-- operators' offset from the other four pieces of Confiscated Artillery.
DELETE FROM `creature` WHERE `guid` BETWEEN 9100208 AND 9100211 AND `id` IN (48699,48698,49499,49523);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100208,48699,1,5034,5685,169,-8264,-119,320.05,2.79,60),
(9100209,48698,1,5034,5685,169,-8261.29,-120,324.67,2.79,60),
(9100210,49499,1,5034,5685,169,-8264,-119,320.05,2.79,60),
(9100211,49523,1,5034,5685,169,-8261.29,-120,324.67,2.79,60);

-- Harrison offers the story quest. The Weathered Nomad takes over after
-- the rendezvous at the top of Maker's Ascent.
UPDATE `quest_template_addon` SET `PrevQuestID`=28613 WHERE `ID`=28736;
UPDATE `creature_template_addon` SET `auras`='84756' WHERE `entry` IN (48699,48698);
UPDATE `creature_template_addon` SET `auras`='82358' WHERE `entry` IN (49499,49523);
DELETE FROM `spell_area` WHERE `spell` IN (90747,92275) AND `area`=5685;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(90747,5685,28404,28613,64,11,3),
(92275,5685,28613,0,64,0,3);

UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry` IN (48699,49499);
UPDATE `creature_template` SET `VehicleId`=1346,`ScriptName`='npc_uldum_artillery_spotter' WHERE `entry`=48728;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (48699,49499) AND `spell_id`=90800;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(48699,90800,1,0),(49499,90800,1,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (48699,49499) AND `SourceEntry`=90800;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(18,48699,90800,9,28497,'Confiscated Artillery - Fire From the Sky'),
(18,49499,90800,9,28736,'Confiscated Artillery - Fire From the Sky (Daily)');

-- The spotter is in the air above the Sahket Wastes, facing the steps. The ride
-- aura separates the artillery event from the ordinary infantry below.
DELETE FROM `phase_area` WHERE `AreaId`=5646 AND `PhaseId`=356;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (5646,356,'Uldum - Artillery Event');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=356 AND `SourceEntry`=5646;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,356,5646,1,90763,1,'Artillery Event - Riding the spotter seat');

-- The battlefield is shared by quest and daily spotters. The controller
-- only populates the stairways while somebody is at the sights.
DELETE FROM `creature` WHERE `guid`=9100212 AND `id`=22515;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`ScriptName`) VALUES
(9100212,22515,1,5034,5646,356,-8433,-58,312,6.12611,60,'npc_uldum_artillery_field');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=91108;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,3,91108,0,31,3,48713,'Artillery Impact - Schnottz Infantryman'),
(13,3,91108,1,31,3,48720,'Artillery Impact - Schnottz Elite Infantryman');
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_artillery_impact';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (91108,'spell_uldum_artillery_impact');
