-- Dampwick's replacement miner belongs to the player who asked for it.
-- Kilag also offers replacement companions while their quests are active.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=35769 AND `id` BETWEEN 0 AND 3) OR (`entryorguid`=35917 AND `id` IN (0,1)));
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lost_isles_foreman_dampwick' WHERE `entry`=35769;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_lost_isles_kilag_gorefang' WHERE `entry`=35917;
UPDATE `gossip_menu_option` SET `OptionType`=1, `OptionNpcFlag`=1 WHERE `MenuID`=10708 AND `OptionID` IN (0,1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10708 AND `SourceEntry` IN (0,1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(15,10708,0,9,14238,0,'Kilag - Replace the scout during Infrared = Infradead'),
(15,10708,1,47,14240,10,'Kilag - Borrow Bastia until To the Cliffs is turned in');

-- Kilag stands in area 4781. Keep the scout through the crossing into 4782.
-- The player reveals assassins by using the Infrared Heat Focals (69303).
DELETE FROM `spell_script_names` WHERE `spell_id`=68338 AND `ScriptName`='spell_lost_isles_heat_vision';
DELETE FROM `spell_area` WHERE `spell`=68338 AND `area`=4781 AND `quest_start`=14238;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(68338,4781,14238,2,3,10,11);

-- Brett, Chawg, Gobber and Grimy Greasefingers have service NPC flags
-- but their sniffed gossip options have no action type.
UPDATE `gossip_menu_option` SET `OptionType`=3, `OptionNpcFlag`=128 WHERE `MenuID` IN (11009,11223) AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `OptionType`=9, `OptionNpcFlag`=131072 WHERE `MenuID`=10722 AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `OptionType`=8, `OptionNpcFlag`=65536 WHERE `MenuID`=11568 AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `OptionType`=1, `OptionNpcFlag`=1, `ActionMenuID`=1221 WHERE `MenuID`=11568 AND `OptionID`=1;

-- Bring the remaining Warchief's Lookout residents into the post-eruption phase.
UPDATE `creature` SET `phaseId`=183 WHERE `map`=648 AND `phaseId`=180 AND `id` IN (39063,39068,39147)
AND `guid` IN (392459,392460,392464,392468,392475,392477,392478,392479,392486,392491);
