-- Grim Batol - normal Firecatchers, Thundercallers and Water Shell.
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_earthshaper_stormbreaker' WHERE `entry` IN (39890,39962);
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_twilight_elementalist' WHERE `entry` IN (39870,40270);

DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN
((76766,'spell_gb_flame_conduit'),(82973,'spell_gb_electric_blast'),(90522,'spell_gb_water_shell'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(76766,'spell_gb_flame_conduit'),
(82973,'spell_gb_electric_blast'),
(90522,'spell_gb_water_shell');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` = 76768;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`Comment`) VALUES
(13,1,76768,31,0,4,'Flame Conduit damages nearby players');
