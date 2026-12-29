-- Grim Batol - normal seers, shadow weavers and the unscripted variants
-- of the Armsmaster and Enforcer. The normal factory defers to the original
-- creature AI on heroic, including SmartAI for entry 39855.
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_crimsonborne_seer' WHERE `entry` IN (39405,40290);
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_azureborne_seer' WHERE `entry` IN (39855,40291);
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_twilight_shadow_weaver' WHERE `entry` = 39954;
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_twilight_war_mage' WHERE `entry` = 40268;
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_twilight_soldier' WHERE `entry` IN (40306,40448);

DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN
((76370,'spell_gb_warped_twilight'),(76411,'spell_gb_meat_grinder'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(76370,'spell_gb_warped_twilight'),
(76411,'spell_gb_meat_grinder');
