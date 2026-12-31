-- Zul'Aman - Halazzi and the shared lightning totem
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_halazzi_spirit_lynx' WHERE `entry`=24143;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_zulaman_totem' WHERE `entry` IN (24224,52755);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=24224;

-- Both challenges use map-local failure flags in Achievement_Criteria.dbc.
DELETE FROM `world_state` WHERE `ID` IN (5846,5861);
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`Comment`) VALUES
(5846,0,'568','Zul''Aman - Daakara - Ring Out!'),
(5861,0,'568','Zul''Aman - Halazzi - Tunnel Vision');
