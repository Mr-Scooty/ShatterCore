-- Zul'Aman - the eagle gauntlet, scouts, wards and Forest Frogs.
UPDATE `creature_template` SET `ScriptName`='npc_zulaman_lookout', `unit_flags`=`unit_flags` | 768 WHERE `entry`=24175;
UPDATE `creature_template` SET `ScriptName`='npc_zulaman_tempest', `unit_flags`=`unit_flags` & ~256 WHERE `entry`=24549;
UPDATE `creature_template` SET `ScriptName`='npc_zulaman_ward', `faction`=1890, `minlevel`=85, `maxlevel`=85 WHERE `entry` IN (23757,23822);
UPDATE `creature_template` SET `ScriptName`='npc_zulaman_forest_frog', `npcflag`=0 WHERE `entry`=24396;
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`) VALUES (24159,2,1,1)
ON DUPLICATE KEY UPDATE `Ground`=2, `Swim`=1, `Flight`=1;

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_zulaman_alert_drums';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (42177,'spell_zulaman_alert_drums');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=43732;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(17,43732,31,1,3,24396,'Amani Hex Stick - target Forest Frogs');

-- Store stock on the two vendors that the frog can transform into.
INSERT IGNORE INTO `npc_vendor` (`entry`,`item`,`maxcount`,`incrtime`)
SELECT IF(`item` IN (22829,22832),24409,24408),`item`,`maxcount`,`incrtime`
FROM `npc_vendor` WHERE `entry`=24396 AND `item` IN (22829,22832,27657,27666,27667);
DELETE FROM `npc_vendor` WHERE `entry`=24396;
DELETE FROM `npc_vendor` WHERE (`entry`,`item`) IN ((24408,33926),(24409,33928));
INSERT INTO `npc_vendor` (`entry`,`item`,`maxcount`,`incrtime`) VALUES
(24408,33926,1,86400), -- Gunter - Sealed Scroll Case
(24409,33928,1,86400); -- Kyren - Hollowed Bone Decanter

UPDATE `smart_scripts` SET `event_flags`=(`event_flags` & ~2) | 4, `comment`=REPLACE(`comment`,'Normal Dungeon','Heroic Dungeon')
WHERE `source_type`=0 AND `entryorguid` IN (23586,23587,24530) AND `event_flags` & 2;

-- Heroic trash. Spells with difficulty rows are resolved by the spell manager.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (23542,23580,23581,23582,23584,23596,23774,23834,23889,24043,24047,24059,24064,24065,24138,24159,24179,24180,24217,24225,24374);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (23542,23580,23581,23582,23584,23596,23774,23834,23889,24043,24047,24059,24064,24065,24138,24159,24179,24180,24217,24225,24374);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(23542,0,0,0,0,100,0,2000,4000,7000,10000,11,42332,0,5,0,0,'Zul''Aman - Axe Thrower - Throw'),
(23542,0,1,0,0,100,0,6000,8000,10000,13000,11,35011,0,2,0,0,'Zul''Aman - Axe Thrower - Knockdown'),
(23542,0,2,0,0,100,0,10000,14000,24000,29000,11,42359,0,1,0,0,'Zul''Aman - Axe Thrower - Axe Volley'),
(23542,0,3,0,0,100,0,4000,5000,9000,12000,11,31566,0,2,0,0,'Zul''Aman - Axe Thrower - Raptor Strike'),
(23580,0,0,0,0,100,0,4000,6000,10000,13000,11,43273,0,2,0,0,'Zul''Aman - Warbringer - Cleave'),
(23580,0,1,0,0,100,0,6000,9000,18000,22000,11,42496,0,1,0,0,'Zul''Aman - Warbringer - Furious Roar'),
(23580,0,2,3,2,100,1,0,30,0,0,43,0,0,1,0,0,'Zul''Aman - Warbringer - Dismount'),
(23580,0,3,4,61,100,0,0,0,0,0,11,43274,2,1,0,0,'Zul''Aman - Warbringer - Summon bear mount'),
(23580,0,4,0,61,100,0,0,0,0,0,11,40743,2,1,0,0,'Zul''Aman - Warbringer - Frenzy'),
(23581,0,0,0,0,100,0,1000,3000,4000,6000,11,97474,0,2,0,0,'Zul''Aman - Medicine Man - Lightning Bolt'),
(23581,0,1,0,14,100,0,50000,35,9000,12000,11,42477,0,7,0,0,'Zul''Aman - Medicine Man - Chain Heal'),
(23581,0,2,0,0,100,0,7000,9000,24000,28000,11,42376,0,1,0,0,'Zul''Aman - Medicine Man - Healing Ward'),
(23581,0,3,0,0,100,0,13000,15000,35000,40000,11,42478,0,1,0,0,'Zul''Aman - Medicine Man - Protective Ward'),
(23582,0,0,0,0,100,0,4000,7000,13000,16000,11,42495,0,1,0,0,'Zul''Aman - Tribesman - Cyclone Strike'),
(23582,0,1,0,13,100,0,9000,13000,0,0,11,36033,0,2,0,0,'Zul''Aman - Tribesman - Kick'),
(23584,0,0,0,0,100,0,5000,7000,14000,18000,11,42747,0,2,0,0,'Zul''Aman - Bear - Crunch Armor'),
(23584,0,1,0,0,100,0,2000,3000,25000,30000,11,42745,0,1,0,0,'Zul''Aman - Bear - Enrage'),
(23596,0,0,0,0,100,0,3000,6000,12000,16000,11,43240,0,1,0,0,'Zul''Aman - Flame Caster - Fireball Volley'),
(23596,0,1,0,0,100,0,7000,9000,26000,30000,11,43242,0,1,0,0,'Zul''Aman - Flame Caster - Blazing Haste'),
(23596,0,2,0,0,100,0,1000,2000,8000,11000,11,43245,0,5,0,0,'Zul''Aman - Flame Caster - Fire Blast'),
(23774,0,0,0,0,100,0,4000,6000,12000,16000,11,43292,0,19,23834,30,'Zul''Aman - Trainer - Incite Rage on nearby dragonhawk'),
(23774,0,1,0,0,100,0,9000,12000,17000,20000,11,20989,0,6,0,0,'Zul''Aman - Trainer - Sleep'),
(23834,0,0,0,0,100,0,6000,9000,16000,20000,11,43294,0,2,0,0,'Zul''Aman - Dragonhawk - Flame Breath'),
(23889,0,0,0,0,100,0,2000,4000,9000,12000,11,9080,0,2,0,0,'Zul''Aman - Savage - Hamstring'),
(23889,0,1,0,0,100,0,5000,8000,9000,12000,11,11971,0,2,0,0,'Zul''Aman - Savage - Sunder Armor'),
(24043,0,0,0,0,100,0,4000,7000,11000,14000,11,43357,0,2,0,0,'Zul''Aman - Lynx - Feral Swipe'),
(24047,0,0,0,0,100,0,5000,7000,12000,16000,11,43352,0,2,0,0,'Zul''Aman - Crocolisk - Tail Swipe'),
(24047,0,1,0,0,100,0,1000,3000,12000,16000,11,43353,0,2,0,0,'Zul''Aman - Crocolisk - Infected Bite'),
(24059,0,0,0,0,100,0,6000,8000,16000,21000,11,43359,0,5,0,0,'Zul''Aman - Beast Tamer - Call of the Beast'),
(24059,0,1,0,0,100,0,10000,13000,18000,23000,11,43361,0,6,0,0,'Zul''Aman - Beast Tamer - Domesticate'),
(24064,0,0,0,4,100,1,0,0,0,0,11,43317,0,1,0,0,'Zul''Aman - Lynx Cub - Dash'),
(24064,0,1,0,0,100,0,3000,5000,10000,13000,11,43358,0,2,0,0,'Zul''Aman - Lynx Cub - Gut Rip'),
(24065,0,0,0,0,100,0,3000,5000,11000,14000,11,43362,0,5,0,0,'Zul''Aman - Handler - Electrified Net'),
(24065,0,1,0,0,100,0,7000,9000,18000,23000,11,43364,0,5,0,0,'Zul''Aman - Handler - Tranquilizing Poison'),
(24138,0,0,0,0,100,0,3000,5000,9000,11000,11,43353,0,2,0,0,'Zul''Aman - Tamed Crocolisk - Infected Bite'),
(24138,0,1,0,0,100,0,6000,8000,14000,17000,11,43352,0,2,0,0,'Zul''Aman - Tamed Crocolisk - Tail Swipe'),
(24159,0,0,0,0,100,0,3000,5000,4000,7000,11,43517,0,2,0,0,'Zul''Aman - Eagle - Talon'),
(24179,0,0,0,0,100,0,1000,3000,5000,8000,11,43526,0,2,0,0,'Zul''Aman - Wind Walker - Lightning Bolt'),
(24179,0,1,0,0,100,0,4000,6000,9000,12000,11,43524,0,5,0,0,'Zul''Aman - Wind Walker - Frost Shock'),
(24179,0,2,0,14,100,0,50000,35,9000,12000,11,43527,0,7,0,0,'Zul''Aman - Wind Walker - Chain Heal'),
(24180,0,0,0,0,100,0,3000,4000,7000,9000,11,15496,0,2,0,0,'Zul''Aman - Protector - Cleave'),
(24180,0,1,0,0,100,0,5000,7000,9000,13000,11,43529,0,2,0,0,'Zul''Aman - Protector - Mortal Strike'),
(24180,0,2,0,0,100,0,8000,10000,14000,18000,11,43530,0,1,0,0,'Zul''Aman - Protector - Piercing Howl'),
(24217,0,0,0,54,100,1,0,0,0,0,38,0,0,1,0,0,'Zul''Aman - Bear Mount - Join the Warbringer in combat'),
(24217,0,1,0,0,100,0,5000,7000,12000,16000,11,42747,0,2,0,0,'Zul''Aman - Bear Mount - Crunch Armor'),
(24225,0,0,0,0,100,0,3000,5000,7000,10000,11,43298,0,2,0,0,'Zul''Aman - Warrior - Strike'),
(24374,0,0,0,0,100,0,4000,7000,11000,14000,11,43673,0,2,0,0,'Zul''Aman - Berserker - Mighty Blow'),
(24374,0,1,2,2,100,1,0,30,0,0,11,28747,0,1,0,0,'Zul''Aman - Berserker - Frenzy'),
(24374,0,2,0,61,100,0,0,0,0,0,1,0,0,1,0,0,'Zul''Aman - Berserker - Announce frenzy');
