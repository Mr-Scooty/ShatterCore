-- Sultan Oogah and Skarf are separately lootable. The Sultan should
-- survive his mount and get back on after they both respawn.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=45205 AND `id`=3) OR (`entryorguid`=45204 AND `id`=2));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(45205,0,3,1,100,100,5000,5000,11,46598,2,19,45204,6,'Sultan Oogah - Out of combat - Ride Skarf'),
(45204,0,2,6,0,0,0,0,11,84437,2,1,0,0,'Skarf - On death - Launch Do the World a Favor');

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_launch_hyena_quest';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (84437,'spell_uldum_launch_hyena_quest');

-- On to Something
UPDATE `creature_template` SET `ScriptName`='npc_uldum_harrison_at_obelisk' WHERE `entry`=45180;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_harrison_to_chamber' WHERE `entry`=45238;
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=11967 AND `OptionID`=0;
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=22 AND `SourceGroup`=4 AND `SourceEntry`=45205 AND `SourceId`=0)
    OR (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=11967 AND `SourceEntry`=0)
    OR (`SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (84475,84437));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(22,4,45205,21,1,1024,0,1,'Sultan Oogah - Only mount while free to move'),
(15,11967,0,9,0,27196,0,0,'I am ready, Doctor Jones! - On to Something in progress'),
(13,1,84475,31,0,3,45180,0,'Summon Harrison 00 - Target Harrison at the obelisk'),
(13,1,84437,31,0,4,0,0,'Launch Quest - Target players');

DELETE FROM `creature_text` WHERE `CreatureID`=45238 AND `GroupID`<3;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 45238,l.line,0,b.`Text`,12,100,b.`ID`,'On to Something' FROM (
    SELECT 0 line,45475 msg UNION ALL
    SELECT 1,45476 UNION ALL
    SELECT 2,45474
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;

DELETE FROM `creature` WHERE `guid`=9100030 AND `id`=45296;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100030,45296,1,5034,5431,169,-9186,-1554,-172.56,3.14,60);
UPDATE `creature_template_addon` SET `auras`='84346' WHERE `entry`=45296;
UPDATE `spell_area` SET `quest_end_status`=9,`aura_spell`=-84473 WHERE `spell`=84347 AND `area`=5423 AND `quest_start`=27141;
DELETE FROM `spell_area` WHERE `spell`=84637 AND `area`=5431 AND `quest_start`=27196;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`quest_end`,`quest_end_status`,`flags`) VALUES
(84637,5431,27196,66,27669,11,3);
