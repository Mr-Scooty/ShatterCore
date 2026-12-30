-- Jin'thala already invokes 71035 for each of the eight class introductions.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_darkspear_introduction';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (71035,'spell_darkspear_introduction');

-- The Tiki Targets must die for The Basics and also handle later practice spells.
UPDATE `creature_template` SET `ScriptName`='npc_darkspear_tiki_target', `StaticFlags`=`StaticFlags` & ~8 WHERE `entry`=38038;
UPDATE `creature_template` SET `ScriptName`='npc_wounded_darkspear_watcher', `RegenHealth`=0 WHERE `entry`=47057;
UPDATE `creature_template` SET `ScriptName`='npc_darkspear_jailor', `npcflag`=1 WHERE `entry`=39062;
UPDATE `creature_template` SET `ScriptName`='npc_captive_spitescale_scout', `npcflag`=0 WHERE `entry`=38142;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10974 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10974;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`) VALUES
(15,10974,1,0,9,24642),
(15,10974,1,1,9,24754),
(15,10974,1,2,9,24762),
(15,10974,1,3,9,24768),
(15,10974,1,4,9,24774),
(15,10974,1,5,9,24780),
(15,10974,1,6,9,24786),
(15,10974,1,7,9,26276);

-- More Than Expected can be replayed at Darkspear Hold.
UPDATE `creature_template` SET `ScriptName`='npc_darkspear_voljin' WHERE `entry`=38966;
UPDATE `creature_template` SET `ScriptName`='npc_echo_isles_zuni' WHERE `entry` IN (38930,38932);
UPDATE `creature_template` SET `ScriptName`='npc_echo_isles_zuni_trigger' WHERE `entry`=38003;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=11126 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionText`,`OptionBroadcastTextID`,`OptionType`,`OptionNpcflag`) SELECT 11126,0,`Text`,38911,1,1 FROM `broadcast_text` WHERE `ID`=38911;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=11126 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`) VALUES
(15,11126,0,0,8,24643),
(15,11126,0,1,8,24755),
(15,11126,0,2,8,24763),
(15,11126,0,3,8,24769),
(15,11126,0,4,8,24775),
(15,11126,0,5,8,24781),
(15,11126,0,6,8,24787),
(15,11126,0,7,8,26277);
