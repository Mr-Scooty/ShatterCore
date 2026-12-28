-- Lockdown! and The Great Escape. The guest visit is independent of
-- the optional conversation with each captive, including the writer.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_schnottz_guests',`flags_extra`=`flags_extra`|128 WHERE `entry`=47970;
UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`gossip_menu_id`=CASE `entry`
    WHEN 47961 THEN 12364 WHEN 47962 THEN 12365 WHEN 47963 THEN 12366 WHEN 47965 THEN 12368 END
WHERE `entry` IN (47961,47962,47963,47965);
UPDATE `creature_template_addon` SET `auras`='87237' WHERE `entry` IN (47961,47962,47963,47964,47965,47967);
DELETE FROM `spell_area` WHERE `spell`=89216 AND `area` IN (5602,5700);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`flags`) VALUES
(89216,5602,28187,28194,64,11,3),
(89216,5700,28187,28194,64,11,3);
DELETE FROM `creature` WHERE `guid` BETWEEN 9100117 AND 9100125 AND `id` IN (47961,47962,47963,47964,47965,47967,47970,47947);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`modelid`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100117,47970,1,5034,5700,325,0,-10674,1085,25.28,0,60),
(9100118,47967,1,5034,5700,325,35633,-10672.7,1088.26,25.1865,3.73246,60),
(9100119,47964,1,5034,5700,325,35666,-10684,1086,25.543,6.17,60),
(9100120,47963,1,5034,5700,325,35468,-10681.2,1090.21,25.3787,5.575,60),
(9100121,47962,1,5034,5700,325,35473,-10679.4,1079.88,25.319,0.784,60),
(9100122,47961,1,5034,5700,325,35481,-10676.6,1090.95,25.193,5.069,60),
(9100123,47965,1,5034,5700,325,35636,-10668.3,1080.59,25.3208,2.51,60),
(9100124,47947,1,5034,5602,325,0,-10685.5,1068.83,24.5094,3.7001,60),
(9100125,47947,1,5034,5602,325,0,-10681.9,1064.68,24.2538,4.62512,60);

-- The five fixed summons already have spell target positions. The
-- sixth uses TARGET_DEST_NEARBY_ENTRY at the captive businessman.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=89221;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,89221,31,3,47964,'Summon Businessman - Pretentious Businessman');
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_the_great_escape';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89225,'spell_uldum_the_great_escape');
UPDATE `creature_template` SET `ScriptName`='npc_uldum_escaping_guest',`unit_flags`=`unit_flags`|768 WHERE `entry` BETWEEN 47984 AND 47989;
DELETE FROM `creature_text` WHERE `CreatureID`=47984;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 47984,0,0,`Text`,12,100,`ID`,'Prolific Writer - The Great Escape'
FROM `broadcast_text` WHERE `ID`=48195;

-- Sending a Message. Keep the existing captain combat rotations and
-- place the third captain on the aft deck of the middle ship.
UPDATE `creature` SET `PhaseId`=325,`equipment_id`=1 WHERE `guid` IN (266557,266571) AND `id` IN (47978,47981);
DELETE FROM `creature` WHERE `guid`=9100126 AND `id`=47980;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100126,47980,1,5034,5602,325,1,-10877,901,18.13,0.105,300);
UPDATE `creature_loot_template` SET `QuestRequired`=1 WHERE `Entry`=47982 AND `Item`=63248;
