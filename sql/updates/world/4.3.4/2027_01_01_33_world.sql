-- Dragon Soul. Restore the Wyrmrest flights and the way out of each Maw.
DELETE FROM `creature` WHERE `map`=967 AND `id` IN (57288,57289,57328);
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`) VALUES
(9011800,57288,967,3,-1787,-2434,48,1.57,300,0),
(9011801,57289,967,3,-1787,-2352,48,4.71,300,0),
(9011802,57328,967,3,-1765,-3054,-181.8,1.57,300,0),
(9011803,57328,967,3,-1765,-1897,-226,4.71,300,0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (57288,57289,57328);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(57288,49213,1,0),
(57289,49213,1,0),
(57328,108202,3,0);
UPDATE `creature_template` SET `VehicleId`=1920, `ScriptName`='npc_ds_transport_drake' WHERE `entry` IN (57474,57475);
UPDATE `creature_template_addon` SET `auras`='108203' WHERE `entry` IN (57328,57377,57378,57379,57443);
UPDATE `creature_template` SET `ScriptName`='npc_ds_wyrmrest_drake' WHERE `entry` IN (57288,57289);
