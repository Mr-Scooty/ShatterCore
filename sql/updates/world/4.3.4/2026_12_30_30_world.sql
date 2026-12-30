-- Captain Tharran's successive assignments are not all available on arrival.
-- Pilot Stonegear's old version of quest 313 predates the Shattering.
DELETE FROM `creature_queststarter` WHERE `id`=1377 AND `quest`=313;
DELETE FROM `creature_questender` WHERE `id`=1377 AND `quest`=313;
UPDATE `quest_template_addon` SET `PrevQuestID`=25724 WHERE `ID` IN (25667,25668,313);
UPDATE `quest_template_addon` SET `PrevQuestID`=25667 WHERE `ID`=25792;
UPDATE `quest_template_addon` SET `PrevQuestID`=25792 WHERE `ID`=25838;
UPDATE `quest_template_addon` SET `PrevQuestID`=25839 WHERE `ID` IN (25840,25841,28868);
UPDATE `quest_template_addon` SET `PrevQuestID`=25882 WHERE `ID`=25932;
UPDATE `quest_template_addon` SET `PrevQuestID`=25932 WHERE `ID` IN (25905,314,25933);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=25882 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=25840;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(19,0,25882,0,8,0,25840,0,0,'A Hand at the Ranch also requires Eliminate the Resistance');

-- The cave scouts have the correct dialogue options and no action on selection.
UPDATE `creature_template` SET `ScriptName`='npc_grizzled_den_mountaineer' WHERE `entry` IN (40991,40994,41056);
UPDATE `gossip_menu_option` SET `OptionType`=1, `OptionNpcflag`=1 WHERE `MenuID` IN (11455,11456,11457) AND `OptionID`=0;
UPDATE `creature_template` SET `ScriptName`='npc_amberstill_stolen_ram' WHERE `entry`=41539;
UPDATE `creature_template` SET `ScriptName`='npc_sergeant_flinthammer' WHERE `entry`=41578;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (11455,11456,11457) AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(15,11455,0,0,9,0,313,0,0,'Dunstan - Relay orders'),
(15,11456,0,0,9,0,313,0,0,'Lewin - Relay orders'),
(15,11457,0,0,9,0,313,0,0,'Valgrum - Relay orders');

-- Put the click on the visible launcher. Its platform previously cast
-- Destroy Platform Event (59099), an unrelated encounter spell.
UPDATE `creature_template` SET `npcflag`=`npcflag` & ~16777216 WHERE `entry`=41327;
UPDATE `creature_template` SET `npcflag`=`npcflag` | 16777216 WHERE `entry`=41398;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (41327,41398) AND `spell_id` IN (59099,77393);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (41398,77393,3,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=41398 AND `SourceEntry`=77393;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(18,41398,77393,0,9,0,25839,0,0,'Launch players on The Ultrasafe Personnel Launcher');

-- Do not let the fire rune or the flare select a nearby player or an unrelated NPC.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (77314,77488);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(13,1,77314,0,31,0,3,41202,0,'Burn Constriction Totem - Constriction Totem'),
(13,1,77488,0,31,0,3,41372,0,'Signal Flare - Frostmane Retreat North'),
(13,1,77488,1,31,0,3,41373,0,'Signal Flare - Frostmane Retreat South');
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dun_morogh_frostmane_objective','spell_dun_morogh_personnel_launcher');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77314,'spell_dun_morogh_frostmane_objective'),
(77488,'spell_dun_morogh_frostmane_objective'),
(77393,'spell_dun_morogh_personnel_launcher'),
(77404,'spell_dun_morogh_personnel_launcher');

-- Reconnect the orphaned builder reaction. Credit the item user directly,
-- before the timed action list can lose its invoker during combat.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=41251 AND `id` IN (3,4);
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid` IN (4125100,4167100) AND `id`=2 AND `action_type`=33;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(41251,0,3,4,8,93773,0,33,50606,0,7,0,0,'Frostmane Builder - Equalize Viewpoint - Credit player'),
(41251,0,4,0,61,0,0,80,4125100,2,1,0,0,'Frostmane Builder - Equalize Viewpoint - React');
UPDATE `smart_scripts` SET `event_flags`=1 WHERE `source_type`=0 AND `entryorguid`=41251 AND `id`=3;
UPDATE `smart_scripts` SET `link`=2, `event_flags`=1 WHERE `entryorguid`=41671 AND `source_type`=0 AND `id`=1;
DELETE FROM `smart_scripts` WHERE `entryorguid`=41671 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(41671,0,2,0,61,0,0,33,41671,0,7,0,0,'Trapped Miner - Rune of Return - Credit player');
