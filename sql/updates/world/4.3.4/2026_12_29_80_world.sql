-- Normal Halls of Origination. These AI factories defer to the original AI on heroic.
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_stone_trogg' WHERE `entry` IN (40251,40252);
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_spatial_flux' WHERE `entry` = 39612;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_energy_flux' WHERE `entry` = 44015;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_flux_animator' WHERE `entry` = 40033;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_star_shard' WHERE `entry` = 40106;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_spatial_anomaly' WHERE `entry` = 40170;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_hoo_arcane_energy','spell_hoo_random_player');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(74880,'spell_hoo_arcane_energy'),
(81013,'spell_hoo_random_player'),
(82382,'spell_hoo_random_player');

-- Preserve the existing boss beam. The normal trash uses a separate pair of endpoints.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` IN (74043,82377) AND `ElseGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,82377,1,31,3,39612,'Energy Flux Spawn Trigger - Spatial Flux'),
(13,1,82377,1,19,1,0,'Energy Flux Spawn Trigger - Normal'),
(13,1,74043,1,31,3,44015,'Energy Flux Visual - Energy Flux'),
(13,1,74043,1,19,1,0,'Energy Flux Visual - Normal');

-- The garden pods and vines are separate from Ammunae's summons.
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_lifewarden_nymph' WHERE `entry` = 40715;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_living_vine' WHERE `entry` = 40668;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_seedling_pod' WHERE `entry` = 40716;
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_hoo_squeeze';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (76026,'spell_hoo_squeeze');

UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_void_lord' WHERE `entry` = 41364;
UPDATE `creature_template` SET `ScriptName` = 'npc_hoo_void_seeker' WHERE `entry` = 41371;
