-- Impending Retribution. The questions and replies already exist. Two
-- creatures used the answer menu as their greeting instead of the question.
UPDATE `creature_template` SET `AIName`='SmartAI', `gossip_menu_id`=CASE `entry`
    WHEN 46603 THEN 12356 WHEN 47715 THEN 12358 WHEN 47930 THEN 12361 END
WHERE `entry` IN (46603,47715,47930);
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID` IN (12356,12358,12361) AND `OptionID`=0;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=47930 AND `OptionBroadcastTextID`=48150;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (12356,12358,12361) AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12356,0,9,28134,'Nomarch Teneth - Impending Retribution'),
(15,12358,0,9,28134,'Sun Priest Asaris - Impending Retribution'),
(15,12361,0,9,28134,'Asaq - Impending Retribution');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid` IN (46603,47715) AND `id`=0) OR (`entryorguid`=47930 AND `id` IN (0,1)));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(46603,0,0,62,12356,0,11,89162,2,7,'Nomarch Teneth - On gossip select - Cast conversation credit'),
(47715,0,0,62,12358,0,11,89163,2,7,'Sun Priest Asaris - On gossip select - Cast conversation credit'),
(47930,0,0,62,12361,0,11,89165,2,7,'Asaq - On gossip select - Cast conversation credit');

-- Thieving Little Pluckers. The original passenger positions were stored
-- as independent spawns. Use their actual seats on the oaf and the scout.
DELETE FROM `creature` WHERE `id` IN (48041,48043) AND `map`=1 AND `areaId`=5642
    AND `guid` IN (263333,263334,263353,263354,263356,263358,263359,263361,263362,263365,263366,263370,263371,263373,263374,263376,263377,263380,263381);
UPDATE `creature` SET `id`=48040 WHERE `guid`=263355 AND `id`=48041;
UPDATE `creature` SET `spawntimesecs`=60 WHERE `id`=48040 AND `map`=1 AND `areaId`=5642;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (48040,48041) AND `spell_id`=46598;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(48040,46598,1,1),(48041,46598,1,1);
DELETE FROM `vehicle_template_accessory` WHERE `entry` IN (48040,48041) AND `seat_id`=0;
INSERT INTO `vehicle_template_accessory` (`entry`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`) VALUES
(48040,48041,0,1,'Pygmy Scout on Pygmy Oaf',8,0);
UPDATE `creature_template` SET `ScriptName`='vehicle_uldum_pygmy_oaf' WHERE `entry`=48040;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (89442,89445) AND `SourceGroup` IN (1,2,4);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,89442,31,3,48040,'Mallet - Oaf'),
(13,2,89442,31,3,48041,'Mallet - Scout'),
(13,4,89442,31,3,48043,'Mallet - Thief'),
(13,1,89445,31,3,48040,'Mallet impact - Oaf'),
(13,2,89445,31,3,48041,'Mallet impact - Scout'),
(13,4,89445,31,3,48043,'Mallet impact - Thief');
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_tahret_mallet';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89445,'spell_uldum_tahret_mallet');
