-- Lost City of the Tol'vir, normal. Leave the original heroic boarding
-- sequence intact. Build each stack from its own summoners, bottom first.
UPDATE `smart_scripts` SET `event_flags` = 5 WHERE `source_type` = 0 AND
   ((`entryorguid` = 44897 AND `id` = 2) OR (`entryorguid` = 44898 AND `id` = 1));
UPDATE `smart_scripts` SET `event_flags` = 4 WHERE `source_type` = 0 AND `entryorguid` = 44898 AND `id` = 0;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND
   ((`entryorguid` = 44896 AND `id` IN (1,2)) OR (`entryorguid` = 44897 AND `id` = 4)
   OR (`entryorguid` = 44898 AND `id` IN (4,5)) OR (`entryorguid` IN (44926,44932) AND `id` = 2));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`comment`) VALUES
(44896,0,1,0,100,2,5000,7000,15000,17000,11,83783,0,0,2,'Pygmy Brute - In combat - Impale'),
(44896,0,2,0,100,2,9000,11000,18000,20000,11,83785,0,0,1,'Pygmy Brute - In combat - Shockwave'),
(44897,0,4,59,100,3,0,0,0,0,11,46598,0,0,23,'Pygmy Scout - On timed event - Ride summoning Brute'),
(44898,0,4,54,100,2,0,0,0,0,67,0,700,700,0,'Pygmy Firebreather - On summon - Schedule boarding'),
(44898,0,5,59,100,3,0,0,0,0,11,47020,0,0,23,'Pygmy Firebreather - On timed event - Ride summoning Scout'),
(44926,0,2,25,100,3,0,0,0,0,11,82791,2,0,1,'Oathsworn Wanderer - On reset - Call Crocolisk'),
(44932,0,2,25,100,3,0,0,0,0,11,82792,2,0,1,'Oathsworn Pathfinder - On reset - Call Falcon');

-- Normal Meteor divides its damage amongst the units hit.
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES (84032,8)
ON DUPLICATE KEY UPDATE `attributes` = `attributes` | 8;

-- The normal AI factory leaves the original AI in place on heroic.
UPDATE `creature_template` SET `ScriptName` = 'npc_lct_oathsworn_tamer' WHERE `entry` = 45097;
UPDATE `creature_template` SET `ScriptName` = 'npc_lct_bonesnapper_scorpid' WHERE `entry` = 45063;
DELETE FROM `spell_script_names` WHERE `spell_id` IN (84236,84237) AND `ScriptName` = 'spell_lct_feral_spirit_link';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(84236,'spell_lct_feral_spirit_link'),
(84237,'spell_lct_feral_spirit_link');
