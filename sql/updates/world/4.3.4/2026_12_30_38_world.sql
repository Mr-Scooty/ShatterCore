-- Bloodtalon Shore. The tame raptor and Zar'jira are objectives, not quest givers.
DELETE FROM `creature_queststarter` WHERE (`quest`=24626 AND `id` IN (37989,38002)) OR (`quest`=24814 AND `id` IN (38225,38306));
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~2 WHERE `entry` IN (37989,38002,39157,38560,38300,38225,38306);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=24626 AND `ConditionTypeOrReference`=8 AND `ConditionValue1` IN (24624,24625);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`) VALUES (19,24626,8,24624),(19,24626,8,24625);

-- Reveal the patrolling raptor to the player with Kijara's lasso. Use seat
-- one of vehicle 617 as specified by Ride Named Raptor (70925).
DELETE FROM `spell_area` WHERE `spell`=49416 AND `area`=4863 AND `quest_start`=24626;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`flags`,`quest_start_status`) VALUES (49416,4863,24626,3,8);
UPDATE `creature_template` SET `ScriptName`='npc_lost_bloodtalon' WHERE `entry`=39157;
UPDATE `creature_template` SET `VehicleId`=617, `ScriptName`='npc_echo_isles_swiftclaw' WHERE `entry`=38002;
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_echo_isles_raptor_rope','spell_spitescale_territorial_fetish');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (70927,'spell_echo_isles_raptor_rope'),(72070,'spell_spitescale_territorial_fetish');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (70874,72070);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`) VALUES
(13,1,70874,31,3,39157),(13,5,72070,31,3,38560);

-- Jornun and Jhash offer their mounts as long as the travel quest is in the log.
UPDATE `creature_template` SET `npcflag`=`npcflag` | 1, `AIName`='SmartAI' WHERE `entry`=38989;
UPDATE `creature_template` SET `VehicleId`=680, `ScriptName`='npc_durotar_quest_mount' WHERE `entry` IN (38991,39239);
UPDATE `gossip_menu_option` SET `OptionType`=1, `OptionNpcflag`=1 WHERE `MenuID`=11189 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (11131,11189) AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`) VALUES
(15,11131,0,47,25035,10),(15,11189,0,47,25171,10);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (38989,10676) AND `id` IN (2,3);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(38989,0,2,3,62,11131,72,0,0,7,'Jornun - Close gossip'),
(38989,0,3,0,61,0,85,73208,2,7,'Jornun - Summon Bloodtalon Thrasher'),
(10676,0,2,3,62,11189,72,0,0,7,'Jhash - Close gossip'),
(10676,0,3,0,61,0,85,73678,2,7,'Jhash - Summon Durotar Riding Wolf');
