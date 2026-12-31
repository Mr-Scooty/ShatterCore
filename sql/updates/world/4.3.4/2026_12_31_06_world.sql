-- Zul'Aman - Daakara
UPDATE `creature_template` SET `ScriptName`='npc_daakara_lynx' WHERE `entry`=52839;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_daakara_claw_rage','spell_daakara_energy_storm','spell_daakara_grievous_throw');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(43149,'spell_daakara_claw_rage'),
(43983,'spell_daakara_energy_storm'),
(97639,'spell_daakara_grievous_throw');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=97647;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,97647,31,3,24136,'Daakara - Sweeping Winds targets Feather Vortices');

-- The bear transformation line was randomly played for a player kill.
UPDATE `creature_text` SET `GroupID`=13, `comment`='Daakara - SAY_TRANSFORMS_BEAR' WHERE `CreatureID`=23863 AND `GroupID`=2 AND `ID`=0 AND `BroadcastTextId`=23175;
UPDATE `creature_text` c JOIN `broadcast_text` b ON b.`ID`=CASE c.`GroupID` WHEN 8 THEN 22410 WHEN 9 THEN 22432 WHEN 10 THEN 22433 ELSE 22435 END
SET c.`Text`=b.`Text`, c.`BroadcastTextId`=b.`ID` WHERE c.`CreatureID`=23863 AND c.`GroupID` BETWEEN 8 AND 11;
