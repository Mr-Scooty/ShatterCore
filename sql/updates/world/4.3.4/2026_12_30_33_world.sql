-- Grelin and Carvo give the quests. Their objectives are not additional quest givers.
DELETE FROM `creature_queststarter` WHERE (`id`=37514 AND `quest`=218) OR (`id`=46268 AND `quest`=27671);
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2 WHERE `entry` IN (37514,46268);

-- A player can finish gathering supplies before asking Jona for the Kharanos handoff.
UPDATE `conditions` SET `ConditionTypeOrReference`=47, `ConditionValue2`=10
WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=24493 AND `ConditionTypeOrReference`=9 AND `ConditionValue1`=24492;

-- Gyromechanic Gears are quest loot. Coldridge provisions and artifacts belong
-- on the boars, wolves and Rockjaw scavengers, not on unrelated mainland mobs.
UPDATE `creature_loot_template` SET `QuestRequired`=1 WHERE `Entry`=41146 AND `Item`=3084;
DELETE FROM `creature_loot_template` WHERE `Entry` IN (40940,40941,41121,41122,41146,41175,41251,41258,41284,41478,41544,41762,42170)
AND `Item` IN (49747,49748,49751) AND `QuestRequired`=0 AND `Chance`<1;

-- 305315 and 305287 patrol the same twelve points on top of one another.
DELETE FROM `creature_addon` WHERE `guid`=305315 AND `waypointPathId`=3053150;
DELETE FROM `waypoint_data` WHERE `id`=3053150;
DELETE FROM `creature` WHERE `guid`=305315 AND `id`=42291 AND `map`=0;

-- Keep the shared quest resources available to the next player.
UPDATE `gameobject` SET `spawntimesecs`=10 WHERE `map`=0 AND `areaId`=132 AND `spawntimesecs`=300
AND `id` IN (201609,201610,201611,201704,201705,201706);
UPDATE `gameobject` SET `spawntimesecs`=30 WHERE `map`=0 AND `zoneId`=1 AND `spawntimesecs`=300
AND `id` IN (276,201608,203129,203130,203385,203452,203964,203965,203966,203967,203968);
UPDATE `creature` SET `spawntimesecs`=30 WHERE `map`=0 AND `zoneId`=1 AND `spawntimesecs`=300
AND `id` IN (37080,41671,41763,42224,42291,46185,46268);
