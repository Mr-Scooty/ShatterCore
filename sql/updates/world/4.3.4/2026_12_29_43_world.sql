-- The Coffer of Promise. Opening the coffer restores the oasis before
-- the player loots the discs. The tracking quest is removed on abandon.
DELETE FROM `terrain_swap_defaults` WHERE `MapId`=1 AND `TerrainSwapMap`=746;
INSERT INTO `terrain_swap_defaults` (`MapId`,`TerrainSwapMap`,`Comment`) VALUES
(1,746,'Uldum - Cradle of the Ancients');
DELETE FROM `terrain_worldmap` WHERE `TerrainSwapMap`=746 AND `WorldMapArea`=748;
INSERT INTO `terrain_worldmap` (`TerrainSwapMap`,`WorldMapArea`,`Comment`) VALUES
(746,748,'Uldum_terrain1');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=25 AND `SourceEntry`=746;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(25,746,0,8,28347,0,'Uldum - Coffer opened'),
(25,746,1,47,28633,66,'Uldum - The Coffer of Promise complete');

DELETE FROM `phase_area` WHERE `AreaId`=5596 AND `PhaseId`=297;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5596,297,'Cradle of the Ancients - Oasis');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (367,297) AND `SourceEntry`=5596;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,367,5596,0,47,28622,66,'Cradle of the Ancients - Three if by Air complete'),
(26,367,5596,0,47,28633,9,'Cradle of the Ancients - Before collecting the discs'),
(26,367,5596,0,14,28347,0,'Cradle of the Ancients - Coffer still closed'),
(26,297,5596,0,8,28347,0,'Cradle of the Ancients - Coffer opened'),
(26,297,5596,1,47,28633,66,'Cradle of the Ancients - The Coffer of Promise complete');

-- Hide the stationary actors during the scene. Brann also offers a
-- restart for a shared quest or an interrupted activation.
DELETE FROM `spell_area` WHERE `spell` IN (92358,92359) AND `area`=5596;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`quest_start_status`,`quest_end_status`,`aura_spell`,`flags`) VALUES
(92358,5596,28622,28633,66,9,-94572,3),
(92359,5596,28633,0,74,0,-94572,3);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_brann_at_cradle' WHERE `entry`=49248;
DELETE FROM `gossip_menu_option` WHERE `MenuID`=12678 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionIcon`,`OptionText`,`OptionBroadcastTextID`,`OptionType`,`OptionNpcflag`)
SELECT 12678,0,0,`Text`,`ID`,1,1 FROM `broadcast_text` WHERE `ID`=49541;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12678 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12678,0,9,28633,'Brann Bronzebeard - The Coffer of Promise in progress'),
(15,12678,0,14,28347,'Brann Bronzebeard - Coffer still closed');
UPDATE `creature_template` SET `VehicleId`=1525,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_coffer_camera' WHERE `entry`=50402;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (51231,51232);
DELETE FROM `creature_text` WHERE `CreatureID`=49472 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 49472,0,0,`Text`,12,100,`ID`,'Brann - Opening the Coffer of Promise' FROM `broadcast_text` WHERE `ID`=49539;

-- The second pair and the lootable coffer belong to the restored oasis.
UPDATE `creature_template_addon` SET `auras`='49414' WHERE `entry` IN (49351,49353);
DELETE FROM `creature` WHERE `guid` IN (9100225,9100226) AND `id` IN (49351,49353);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100225,49351,1,5034,5596,297,-10808.7,-336.41,5.06,5.61,60),
(9100226,49353,1,5034,5596,297,-10810.3,-351.29,5.36,0.83,60);
DELETE FROM `gameobject_addon` WHERE `guid`=9100112;
DELETE FROM `gameobject` WHERE `guid`=9100112 AND `id`=207294;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(9100112,207294,1,5034,5596,297,-10804.6,-344.26,5.35,3.32,-0.996024,0.089085,2,255,1);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (9100112,7,100);
