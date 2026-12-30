-- Use the client quest taxis for Mathel (2201), the bombing run (2203),
-- Gryth's Loch Modan trip (2206) and Rixa's return flight (2207).
UPDATE `creature_template` SET `npcflag`=`npcflag` | 16777216 WHERE `entry` IN (41848,42092);
DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry`=41848 AND `spell_id` IN (43767,78025)) OR (`npc_entry`=42092 AND `spell_id`=78510) OR (`npc_entry`=42175 AND `spell_id` IN (43767,78680));
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(41848,78025,3,0),
(42092,78510,3,0),
(42175,78680,3,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND ((`SourceGroup`=41848 AND `SourceEntry` IN (43767,78025)) OR (`SourceGroup`=42092 AND `SourceEntry`=78510));
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=4360 AND `SourceEntry`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(18,41848,78025,0,47,0,25998,74,0,'Mathel - Get to the Airfield is active or rewarded'),
(18,42092,78510,0,9,0,26094,0,0,'Repaired Bomber - Striking Back is incomplete'),
(15,4360,1,0,47,0,26131,10,0,'Gryth - Reinforcements for Loch Modan is in the quest log');

UPDATE `gossip_menu_option` SET `OptionType`=1, `OptionNpcflag`=1 WHERE `MenuID`=4360 AND `OptionID`=1;
DELETE FROM `smart_scripts` WHERE `entryorguid`=1573 AND `source_type`=0 AND `id` IN (3,4);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(1573,0,3,4,62,4360,1,72,0,0,7,0,0,'Gryth Thurden - Loch Modan - Close gossip'),
(1573,0,4,0,61,0,0,11,78672,2,7,0,0,'Gryth Thurden - Loch Modan - Fly to Pilot Hammerfoot');

-- Either breadcrumb can lead to the pilot.
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=26854 AND `PrevQuestID`=28567;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=26854 AND `ConditionTypeOrReference`=8 AND `ConditionValue1` IN (28567,26131);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(19,0,26854,0,8,0,28567,0,0,'The Lost Pilot follows Heros Call'),
(19,0,26854,1,8,0,26131,0,0,'The Lost Pilot follows Reinforcements for Loch Modan');

-- Restrict the cone and bomb to the corresponding targets. All three enemy
-- templates already grant 42093 when killed.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (78369,78499);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(13,1,78369,0,31,0,3,42046,0,'Extinguish Fire - Burning Bomber'),
(13,1,78499,0,31,0,3,41902,0,'Iron Hammer Bomb - Dark Iron Pyromancer'),
(13,1,78499,1,31,0,3,42003,0,'Iron Hammer Bomb - Dark Iron Golem'),
(13,1,78499,2,31,0,3,42012,0,'Iron Hammer Bomb - Dark Iron Invader');

UPDATE `creature_template` SET `ScriptName`='npc_ironforge_burning_bomber' WHERE `entry`=42046;
UPDATE `creature_template` SET `ScriptName`='npc_ironforge_grimaxe_golem' WHERE `entry`=42008;
UPDATE `creature` SET `spawntimesecs`=60 WHERE `map`=0 AND `areaId`=5115 AND `id` IN (41902,42003,42012) AND `spawntimesecs`=300;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_ironforge_iron_hammer_bomb';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (78499,'spell_ironforge_iron_hammer_bomb');
