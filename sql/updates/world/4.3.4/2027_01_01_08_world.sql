-- Bastion of Twilight, 10/25 normal
START TRANSACTION;

-- Patch 4.2 removed one of each bound elemental from the Council chamber.
UPDATE `creature` SET `spawnMask`=`spawnMask` & ~3 WHERE `map`=671 AND (`guid`,`id`) IN
( (254121,49817), (254097,49821), (254074,49825), (254103,49826) );

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN
(45676,45687,45699,45700,45703,45721,45858,45885,46951,46952,47081,47086,47087,47150,47151,47152,47161,47180,47302);
UPDATE `creature_template` SET `flags_extra`=`flags_extra` | 128 WHERE `entry` IN (45721,45885,47180,47302);

-- The 25-player templates have no drop tables of their own.
UPDATE `creature_template` d JOIN `creature_template` n ON n.`difficulty_entry_1`=d.`entry`
SET d.`lootid`=n.`lootid`
WHERE n.`entry` IN (45700,49813,49817,49821,49825,49826) AND d.`lootid`=0;

-- Preserve Dark Pool and the pre-pull channel. Difficulty flags 2 and 4
-- select the appropriate Empower Elemental aura for each raid size.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND
((`entryorguid`=45265 AND `id`=1) OR (`entryorguid`=45267 AND `id` IN (1,2))
 OR (`entryorguid` IN (45676,45687,45699,45700,45703,45721,45858,45885,46951,46952,47081,47086,47087,47150,47151,47152,47161,47180,47302) AND `id` BETWEEN 0 AND 2));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(45265,0,1,9,100,6,30,100,5000,7000,11,95440,0,2,0,0,'Twilight Soul Blade - Distant victim - Cast Shadow Bolt (Normal)'),
(45267,0,1,0,100,6,7000,8000,15000,17000,11,84838,1,5,0,0,'Twilight Phase-Twister - In combat - Cast Twist Phase (Normal)'),
(45267,0,2,9,100,6,30,100,5000,7000,11,95440,0,2,0,0,'Twilight Phase-Twister - Distant victim - Cast Shadow Bolt (Normal)'),
(46951,0,0,0,100,6,5000,9000,13000,17000,11,87704,0,2,0,0,'Chosen Warrior - In combat - Cast Hamstring (Normal)'),
(46951,0,1,9,100,6,30,100,5000,7000,11,95440,0,2,0,0,'Chosen Warrior - Distant victim - Cast Shadow Bolt (Normal)'),
(46952,0,0,0,100,6,3000,7000,11000,15000,11,87707,0,5,0,0,'Chosen Seer - In combat - Cast Flame Shock (Normal)'),
(46952,0,1,0,100,6,1000,2000,4000,6000,11,87710,64,2,0,0,'Chosen Seer - In combat - Cast Lava Bolt (Normal)'),
(47081,0,0,0,100,6,3000,5000,6000,9000,11,87898,0,5,0,0,'Elemental Firelord - In combat - Cast Molten Burst (Normal)'),
(47081,0,1,23,100,2,88065,1,20500,21500,11,87903,0,1,0,0,'Elemental Firelord - While empowered - Cast Volcanic Wrath (Normal)'),
(47081,0,2,23,100,4,93359,1,20500,21500,11,87903,0,1,0,0,'Elemental Firelord - While empowered - Cast Volcanic Wrath (Normal)'),
(47086,0,0,0,100,6,6000,9000,16000,21000,11,88219,0,1,0,0,'Crimsonborne Firestarter - In combat - Cast Burning Twilight (Normal)'),
(47086,0,1,0,100,6,10000,13000,19000,23000,11,88226,0,1,0,0,'Crimsonborne Firestarter - In combat - Cast Crimson Flames (Normal)'),
(47302,0,0,54,100,7,0,0,0,0,11,88231,2,1,0,0,'Crimson Flames - On summon - Cast Crimson Flames (Normal)'),
(47087,0,0,0,100,6,2000,5000,19000,22000,11,88204,0,1,0,0,'Azureborne Destroyer - In combat - Cast Arcane Infused Fists (Normal)'),
(47087,0,1,0,100,6,8000,12000,16000,20000,11,88178,0,2,0,0,'Azureborne Destroyer - In combat - Cast Stasis Strike (Normal)'),
(47150,0,0,0,100,6,6000,9000,13000,16000,11,87917,0,2,0,0,'Earth Ravager - In combat - Cast Petrify Skin (Normal)'),
(47150,0,1,23,100,2,88065,1,20500,21500,11,87920,0,5,0,0,'Earth Ravager - While empowered - Cast Tremors (Normal)'),
(47150,0,2,23,100,4,93359,1,20500,21500,11,87920,0,5,0,0,'Earth Ravager - While empowered - Cast Tremors (Normal)'),
(47180,0,0,54,100,7,0,0,0,0,11,87932,2,1,0,0,'Tremors - On summon - Cast Tremors (Normal)'),
(47151,0,0,0,100,6,4000,7000,7000,10000,11,87870,0,5,0,0,'Wind Breaker - In combat - Cast Gale Wind (Normal)'),
(47151,0,1,23,100,2,88065,1,20500,21500,11,87875,0,1,0,0,'Wind Breaker - While empowered - Cast Violent Gale Storm (Normal)'),
(47151,0,2,23,100,4,93359,1,20500,21500,11,87875,0,1,0,0,'Wind Breaker - While empowered - Cast Violent Gale Storm (Normal)'),
(47152,0,0,0,100,6,9000,13000,25000,30000,11,88065,0,1,0,0,'Twilight Elementalist - In combat - Cast Empower Elemental (Normal)'),
(47152,0,1,0,100,6,1000,3000,4000,6000,11,88079,64,2,0,0,'Twilight Elementalist - In combat - Cast Frostfire Bolt (Normal)'),
(47161,0,0,4,100,7,0,0,0,0,11,88192,2,1,0,0,'Twilight Brute - On aggro - Cast Brutal Strikes (Normal)'),
(47161,0,1,0,100,6,9000,14000,21000,25000,11,88133,0,1,0,0,'Twilight Brute - In combat - Cast Whirling Blades (Normal)'),
(45676,0,0,0,100,6,5000,8000,10000,13000,11,85482,0,1,0,0,'Faceless Guardian - In combat - Cast Shadow Volley (Normal)'),
(45676,0,1,0,100,6,15000,19000,35000,40000,11,85412,0,1,0,0,'Faceless Guardian - In combat - Cast Pooled Blood (Normal)'),
(45676,0,2,9,100,6,30,100,5000,7000,11,95440,0,2,0,0,'Faceless Guardian - Distant victim - Cast Shadow Bolt (Normal)'),
(45721,0,0,54,100,7,0,0,0,0,8,0,0,1,0,0,'Pooled Blood - On summon - Keep the pool passive (Normal)'),
(45721,0,1,54,100,7,0,0,0,0,11,85470,2,1,0,0,'Pooled Blood - On summon - Cast Pooled Blood (Normal)'),
(45721,0,2,60,100,6,3000,3000,3000,3000,11,85477,2,1,0,0,'Pooled Blood - Every three seconds - Summon Congealed Blood (Normal)'),
(45858,0,0,54,100,7,0,0,0,0,49,0,0,17,0,50,'Congealed Blood - On summon - Attack a nearby player (Normal)'),
(45687,0,0,0,100,6,8000,12000,26000,30000,11,85556,0,1,0,0,'Twilight-Shifter - In combat - Cast Twilight Shift (Normal)'),
(45699,0,0,0,100,6,1000,3000,4000,6000,11,85544,64,5,0,0,'Twilight Shadow Mender - In combat - Cast Shadow Bolt (Normal)'),
(45700,0,0,0,100,6,2000,4000,5000,7000,11,85544,64,2,0,0,'Twilight Portal Shaper - In combat - Cast Shadow Bolt (Normal)'),
(45700,0,1,0,100,6,8000,12000,23000,28000,11,85528,0,1,0,0,'Twilight Portal Shaper - In combat - Cast Shape Portal (Normal)'),
(45885,0,0,54,100,7,0,0,0,0,11,85529,2,1,0,0,'Twilight Portal - On summon - Cast Shape Portal (Normal)'),
(45703,0,0,54,100,7,0,0,0,0,49,0,0,17,0,50,'Faceless Minion - On summon - Attack a nearby player (Normal)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=3 AND `SourceEntry` IN (88065,93359);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,3,88065,0,31,3,47081,'Empower Elemental - Elemental Firelord'),
(13,3,88065,1,31,3,47150,'Empower Elemental - Earth Ravager'),
(13,3,88065,2,31,3,47151,'Empower Elemental - Wind Breaker'),
(13,3,93359,0,31,3,47081,'Empower Elemental - Elemental Firelord'),
(13,3,93359,1,31,3,47150,'Empower Elemental - Earth Ravager'),
(13,3,93359,2,31,3,47151,'Empower Elemental - Wind Breaker');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_bot_random_raid_target','spell_bot_empower_elemental','spell_bot_twilight_shift','spell_bot_shadow_mending');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(88219,'spell_bot_random_raid_target'),
(87880,'spell_bot_random_raid_target'),
(88065,'spell_bot_empower_elemental'),
(93359,'spell_bot_empower_elemental'),
(85556,'spell_bot_twilight_shift'),
(85575,'spell_bot_shadow_mending');
COMMIT;
