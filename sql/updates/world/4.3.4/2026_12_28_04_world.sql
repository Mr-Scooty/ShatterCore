-- Defias Reaper / Watcher and Defias Cannon. Vehicle.dbc kits 1389/1390
-- already provide a control seat. 90102 gives the clicker a different kit.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (47403,47404,48266) AND `spell_id`=43671;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(47403,43671,1,0),
(47404,43671,1,0),
(48266,43671,1,0);

-- Spell clicks use the base entry in both difficulties. Keep the previous
-- bindings for heroic. On normal, require On Fire! on the clicked golem.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (47403,47404,48266)
  AND `SourceEntry` IN (43671,90102) AND `ConditionTypeOrReference` IN (1,19);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`Comment`) VALUES
(18,47403,90102,19,0,2,'Defias Reaper - Existing heroic click'),
(18,47404,90102,19,0,2,'Defias Watcher - Existing heroic click'),
(18,48266,90102,19,0,2,'Defias Cannon - Existing heroic click'),
(18,47403,43671,19,0,1,'Defias Reaper - Ride on normal'),
(18,47404,43671,19,0,1,'Defias Watcher - Ride on normal'),
(18,48266,43671,19,0,1,'Defias Cannon - Ride on normal'),
(18,47403,43671,1,1,91737,'Defias Reaper - Requires On Fire!'),
(18,47404,43671,1,1,91737,'Defias Watcher - Requires On Fire!');

UPDATE `creature_template` SET `spell1`=91723, `spell2`=91726, `spell3`=91727 WHERE `entry` IN (47403,47404);
-- The aimed Cannonball (91788) launches the normal impact spell (95491).
UPDATE `creature_template` SET `unit_flags`=`unit_flags` & ~0x02000000, `spell1`=91788, `spell2`=0, `spell3`=0 WHERE `entry`=48266;

-- Ball and Chain (207079) casts Go Bananas on use.
DELETE FROM `spell_script_names` WHERE `spell_id`=90094 AND `ScriptName`='spell_deadmines_go_bananas';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (90094,'spell_deadmines_go_bananas');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (48278,48440,48441,48442) AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (48278,48440,48441,48442) AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
SELECT `entry`,0,0,2,500,1500,2500,3500,11,91038,64,2,'Mining Monkey - In Combat - Throw at victim (normal)'
FROM `creature_template` WHERE `entry` IN (48278,48440,48441,48442);
