-- Greely accompanies the player through the Kaja'mite Cavern. The personal
-- summon replaces the shared stand-in at the entrance.
DELETE FROM `creature` WHERE `guid`=9000402 AND `id`=39199 AND `map`=648;
UPDATE `quest_template` SET `RewardSpell`=73604 WHERE `ID`=25110;

-- Captives and their freed counterparts must never be visible together.
-- Pair the existing type 5, 7, 8 and 9 invisibility auras with the four
-- detection spells removed by 73604, 73602, 73613 and 73614 respectively.
UPDATE `creature_addon` SET `auras`='73617 68231' WHERE `guid`=394435;
UPDATE `creature_addon` SET `auras`='73617 66403' WHERE `guid`=394492;
UPDATE `creature_addon` SET `auras`='73617 66404' WHERE `guid`=394452;
UPDATE `creature_addon` SET `auras`='73617 66405' WHERE `guid`=394469;
DELETE FROM `spell_area` WHERE `spell`=73568 AND `area`=4923 AND `quest_start`=25109;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(73568,4923,25109,25110,2,3,74,11);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=73603;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,73603,31,3,38124,'Summon Assistant Greely at her captive position');
DELETE FROM `spell_script_names` WHERE `spell_id`=73616 AND `ScriptName`='spell_lost_isles_mine_party';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (73616,'spell_lost_isles_mine_party');
DELETE FROM `spell_area` WHERE `spell`=73616 AND `area` IN (4923,4924,4951) AND `quest_start`=25110;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(73616,4923,25110,25125,2,3,64,11),
(73616,4924,25110,25125,2,3,64,11),
(73616,4951,25110,25125,2,3,64,11);

-- 39198/39200/39201 are the initial rescues. The DBC resummon spells
-- use separate entries when the player returns to the mine.
UPDATE `creature_template` SET `AIName`='SmartAI', `unit_flags`=`unit_flags` | 512
WHERE `entry` IN (39198,39199,39200,39201,39203,39204,39205);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (39198,39199,39200,39201,39203,39204,39205) AND `id` IN (2,3);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(39199,0,2,3,54,100,29,2,145,7,'Assistant Greely - On summon - Follow player'),
(39199,0,3,0,61,100,1,0,0,7,'Assistant Greely - Linked - Say idea line'),
(39198,0,2,0,54,100,29,3,100,7,'Ace - On summon - Follow player'),
(39200,0,2,0,54,100,29,3,210,7,'Izzy - On summon - Follow player'),
(39201,0,2,0,54,100,29,3,260,7,'Gobber - On summon - Follow player'),
(39203,0,2,0,54,100,29,3,100,7,'Ace - On summon - Follow player'),
(39204,0,2,0,54,100,29,3,210,7,'Izzy - On summon - Follow player'),
(39205,0,2,0,54,100,29,3,260,7,'Gobber - On summon - Follow player');
