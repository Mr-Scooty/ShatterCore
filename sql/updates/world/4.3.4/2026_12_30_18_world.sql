-- Old Friends. 73137 boards the player in seat 1. Sassy (38869) rides in
-- seat 0. The single-seat vehicle of the other bomber cannot carry both.
UPDATE `creature_template` SET `VehicleId`=657 WHERE `entry`=38918;

-- Old Friends completes on acceptance and Warchief's Emissary completes
-- with its provided package. Both trips must remain available until turn-in.
UPDATE `conditions` SET `ConditionTypeOrReference`=47, `ConditionValue2`=10
WHERE `ConditionTypeOrReference`=9 AND (
    (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=11146 AND `SourceEntry`=0 AND `ConditionValue1`=25023) OR
    (`SourceTypeOrReferenceId`=18 AND `SourceGroup`=38918 AND `SourceEntry`=46598 AND `ConditionValue1`=25023) OR
    (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=12582 AND `SourceEntry`=0 AND `ConditionValue1`=25266));

-- Only cast the personal Doc summon when the shore and Near Death checks pass.
UPDATE `spell_area` SET `flags`=`flags` | 2 WHERE `spell`=69018 AND `area`=4721 AND `quest_start`=14239;

-- Sassy escaped with us. The phase 183 clone belongs at Warchief's Lookout
-- (25066 turn-in POI), with the land mines and aircraft on the coast below.
UPDATE `creature` SET `areaId`=4912, `position_x`=1627, `position_y`=2729, `position_z`=80.216, `orientation`=3.3
WHERE `guid`=9000409 AND `map`=648 AND `id`=38387 AND `PhaseId`=183;

-- Town defenders must not lose their quest and service NPCs to ambient
-- Oomlot warriors. Preserve the template flags when setting spawn overrides.
UPDATE `creature` c JOIN `creature_template` t ON t.`entry`=c.`id`
SET c.`unit_flags`=IF(c.`unit_flags`=0,t.`unit_flags`,c.`unit_flags`) | 0x200
WHERE c.`map`=648 AND c.`PhaseId` IN (181,182) AND c.`position_x` BETWEEN 880 AND 960
  AND c.`position_y` BETWEEN 2300 AND 2380 AND t.`faction` IN (2159,2160) AND t.`npcflag`<>0;

-- Warchief's Revenge. The template inherited the flags of a dead deckhand.
-- The 11 actual corpses carry Permanent Feign Death on their spawns.
UPDATE `creature` c JOIN `creature_addon` a USING (`guid`)
SET c.`unit_flags`=0x22008300, c.`dynamicflags`=0x20
WHERE c.`id`=36176 AND c.`map`=648 AND c.`PhaseId`=179 AND a.`auras`='31261';
UPDATE `creature_template` SET `AIName`='PassiveAI', `unit_flags`=`unit_flags` & ~0x22000300, `unit_flags2`=`unit_flags2` & ~1,
    `dynamicflags`=`dynamicflags` & ~0x20 WHERE `entry`=36176;

-- Positive PrevQuestID also joins the core's list of alternative predecessors.
-- Keep every required quest in the same negative group to avoid shortcuts.
UPDATE `quest_template_addon` SET `NextQuestID`=14248, `ExclusiveGroup`=-14014 WHERE `ID`=14014;
UPDATE `quest_template_addon` SET `NextQuestID`=24952, `ExclusiveGroup`=-24945 WHERE `ID`=24942;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID` IN (14248,24952,25251);
-- Leave the two romance quests as alternatives. Require the cage rescues
-- independently, regardless of which of the two turn-ins was last.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=25251 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=25214;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,25251,8,25214,'Lost Isles - Final Confrontation also requires Escape Velocity');

-- Rocket Boot Boost requires spell focus 1648 at Coach Crosscheck.
DELETE FROM `gameobject` WHERE `guid`=9104012 AND `id`=202362;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT 9104012,202362,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,0,1,300,255,1
FROM `creature` WHERE `guid`=393672 AND `id`=38738 AND `map`=648 AND `PhaseId`=182;

-- The Satchel's missile already activates objects in the blast radius.
-- Limit it to land mines and use normal goober credit once per detonation.
DELETE FROM `spell_script_names` WHERE `spell_id`=73425 AND `ScriptName`='spell_lost_isles_grenade';
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=73425 AND `SourceGroup`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,73425,31,5,202472,'Lost Isles - detonate land mines at the grenade impact');
UPDATE `gameobject_template` SET `Data1`=25058 WHERE `entry`=202472;
