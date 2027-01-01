-- Wyrmrest Summit. Let Thrall wait until the raid is ready to defend the ritual.
DELETE FROM `gossip_menu` WHERE `MenuID`=13355 AND `TextID`=18867;
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES (13355,18867,15595);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=13355 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionText`,`OptionBroadcastTextID`,`OptionType`,`OptionNpcflag`,`VerifiedBuild`)
SELECT 13355,0,`Text`,56522,1,1,15595 FROM `broadcast_text` WHERE `ID`=56522;
UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`gossip_menu_id`=13355,`ScriptName`='npc_ds_thrall_summit' WHERE `entry`=56667;
UPDATE `gameobject_template` SET `ScriptName`='go_ds_aspect_crystal' WHERE `entry` IN (209873,209874,209875);
