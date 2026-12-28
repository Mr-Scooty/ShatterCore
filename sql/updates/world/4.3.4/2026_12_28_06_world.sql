-- Deadmines normal. Timings without captures are estimates. All events
-- require difficulty 0 (flag 2), plus flag 1 for one-shot actions.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `ScriptName`='' AND `entry` IN
(48229,48230,48262,48279,48338,48351,48341,48342,48343,48417,48418,48419,48420,48445,48447,48450,48451,48502,48505,48521,48522);

-- Keep the existing cannon crews' out-of-combat actions (IDs 0-4).
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `id` BETWEEN 20 AND 25 AND `entryorguid` IN
(48229,48230,48262,48279,48338,48351,48341,48342,48343,48417,48418,48419,48420,48445,48447,48450,48451,48502,48505,48521,48522,
 -375926,-375931,-375948,-375951,-376005,-376007,-376036,-376042,-376082);

INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
-- Entrance
(48229,20,0,2,2000,4000,6000,9000,11,89663,0,1,0,0,'Kobold Digger - In Combat - Candle Blast'),
(48230,20,0,2,4000,6000,9000,12000,11,91045,0,2,0,0,'Ogre Henchman - In Combat - Uppercut'),
(48230,21,0,2,1000,3000,18000,22000,11,92747,0,1,0,0,'Ogre Henchman - In Combat - Ogrish Motivation'),
(48262,20,0,2,3000,5000,7000,10000,11,91050,0,2,0,0,'Ogre Bodyguard - In Combat - Bonk'),
(48262,21,2,3,0,40,0,0,11,91053,0,1,0,0,'Ogre Bodyguard - At 40% health - Frenzy'),
-- Mast Room
(48279,20,0,2,3000,5000,12000,16000,11,91036,0,5,20,1,'Goblin Overseer - In Combat - Motivate'),
(48279,21,0,2,1000,2000,30000,34000,11,91034,32,1,0,0,'Goblin Overseer - In Combat - Threatening Shout'),
(48445,20,0,2,3000,6000,12000,16000,11,90098,0,5,50,1,'Oaf Lackey - In Combat - Axe to the Head'),
(48445,21,2,3,0,30,0,0,11,8599,0,1,0,0,'Oaf Lackey - At 30% health - Enrage'),
(48338,20,0,2,3000,5000,9000,12000,11,91032,0,5,10,1,'Mine Bunny - In Combat - Drunken Haze'),
(48351,20,0,2,3000,5000,9000,12000,11,91032,0,5,10,1,'Mine Bunny - In Combat - Drunken Haze'),
(48338,21,28,2,0,0,0,0,19,33554432,0,7,0,0,'Mine Bunny - Passenger removed - Make dropped drink selectable'),
(48351,21,28,2,0,0,0,0,19,33554432,0,7,0,0,'Mine Bunny - Passenger removed - Make dropped drink selectable'),
(48341,20,73,2,0,0,0,0,41,0,0,1,0,0,'Goblin Cocktail - On Spellclick - Despawn'),
(48342,20,73,2,0,0,0,0,41,0,0,1,0,0,'Goblin Cocktail - On Spellclick - Despawn'),
(48343,20,73,2,0,0,0,0,41,0,0,1,0,0,'Goblin Cocktail - On Spellclick - Despawn'),
-- Foundry
(48418,20,25,2,0,0,0,0,11,92001,34,1,0,0,'Defias Envoker - On Reset - Envoker''s Shield'),
-- Normal Renegade Strength is an indefinite channel in 15595. Let it run
-- for five seconds before the first Holy Fire interrupts it.
(48418,21,0,2,5500,5500,9000,12000,11,91004,65,2,0,0,'Defias Envoker - In Combat - Holy Fire'),
(48418,22,0,3,500,500,0,0,11,90047,32,19,48419,15,'Defias Envoker - In Combat - Renegade Strength on nearby miner'),
(48419,20,0,2,5000,9000,14000,18000,11,90994,0,5,40,1,'Defias Miner - In Combat - Tunnel'),
(48420,20,0,2,5000,9000,14000,18000,11,90994,0,5,40,1,'Defias Digger - In Combat - Tunnel'),
-- Tunnel to Ironclad Cove
(48417,20,4,2,0,0,0,0,28,90389,0,1,0,0,'Defias Blood Wizard - On Aggro - Stop Blood Channeling'),
(48417,21,0,2,0,500,2300,3000,11,90938,64,2,0,0,'Defias Blood Wizard - In Combat - Bloodbolt'),
(48417,22,0,2,6000,9000,20000,25000,11,90932,1,2,0,0,'Defias Blood Wizard - In Combat - Ragezone'),
(48502,20,9,2,5,30,12000,15000,11,90928,0,2,0,0,'Defias Enforcer - At range - Charge'),
(48502,21,0,2,4000,7000,10000,14000,11,90925,0,2,0,0,'Defias Enforcer - In Combat - Bloodbath'),
(48502,22,2,3,0,35,0,0,11,90929,0,1,0,0,'Defias Enforcer - At 35% health - Recklessness'),
(48505,20,4,2,0,0,0,0,28,90954,0,1,0,0,'Defias Shadowguard - On Aggro - Remove Camouflage'),
(48505,21,0,2,2000,4000,5000,8000,11,90951,0,2,0,0,'Defias Shadowguard - In Combat - Sinister Strike'),
(48505,22,0,2,5000,8000,12000,17000,11,90956,0,6,40,1,'Defias Shadowguard - In Combat - Shadowstep'),
(48505,23,0,2,9000,12000,16000,20000,11,90960,0,5,35,1,'Defias Shadowguard - In Combat - Whirling Blades'),
(48505,24,2,3,0,40,0,0,11,90958,0,1,0,0,'Defias Shadowguard - At 40% health - Evasion'),
-- Ironclad Cove
(48521,20,0,2,0,500,2800,3600,11,90398,64,2,0,0,'Defias Squallshaper - In Combat - Seaswell'),
(48522,20,9,2,5,25,9000,13000,11,90905,0,2,0,0,'Defias Pirate - At range - Leaping Cleave'),
(48447,20,0,2,1500,3000,5000,7000,11,90913,0,2,0,0,'Monstrous Parrot - In Combat - Eye Gouge'),
(48447,21,0,2,4000,6000,9000,12000,11,90920,0,2,0,0,'Monstrous Parrot - In Combat - Eye Peck'),
(48450,20,0,2,1500,3000,5000,7000,11,90913,0,2,0,0,'Sunwing Squawker - In Combat - Eye Gouge'),
(48450,21,0,2,4000,6000,9000,12000,11,90920,0,2,0,0,'Sunwing Squawker - In Combat - Eye Peck'),
(48451,20,0,2,1500,3000,5000,7000,11,90913,0,2,0,0,'Ol'' Beaky - In Combat - Eye Gouge'),
(48451,21,0,2,4000,6000,9000,12000,11,90920,0,2,0,0,'Ol'' Beaky - In Combat - Eye Peck');

-- A spawn-specific SmartAI replaces the template's list. Include the
-- normal rotation for the kobold, ogre and pirates manning the cannons.
INSERT INTO `smart_scripts` (`entryorguid`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`)
SELECT -CAST(c.`guid` AS SIGNED),s.`id`,s.`event_type`,s.`event_flags`,s.`event_param1`,s.`event_param2`,s.`event_param3`,s.`event_param4`,
s.`action_type`,s.`action_param1`,s.`action_param2`,s.`target_type`,s.`target_param1`,s.`target_param2`,s.`comment`
FROM `creature` c INNER JOIN `smart_scripts` s ON s.`entryorguid`=c.`id`
WHERE c.`map`=36 AND c.`guid` IN (375926,375931,375948,375951,376005,376007,376036,376042,376082)
  AND s.`source_type`=0 AND s.`id` BETWEEN 20 AND 25 AND s.`entryorguid` IN (48229,48230,48522);

-- Only make the four drinks clickable when they fall off. The tray has
-- its own seat. SourceGroup for Smart events is the event ID plus one.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=22 AND `SourceEntry` IN (48338,48351) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`)
SELECT DISTINCT 22,22,`entry`,`accessory_entry`-48341,31,0,3,`accessory_entry`,'Mine Bunny - Match Goblin Cocktail passenger'
FROM `vehicle_template_accessory` WHERE `entry` IN (48338,48351) AND `accessory_entry` IN (48341,48342,48343);

-- Both haste effects are for the kobolds. Whirling Blades' normal pulse
-- previously matched only the three adds in Vanessa's encounter.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND
 ((`SourceEntry`=92747 AND `SourceGroup`=3 AND `ElseGroup`=0) OR
  (`SourceEntry`=90962 AND `SourceGroup`=1 AND `ElseGroup` BETWEEN 3 AND 6));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,3,92747,0,31,0,3,48229,'Ogrish Motivation - Target Kobold Diggers'),
(13,1,90962,3,31,0,3,48502,'Whirling Blades - Target Defias Enforcer'),
(13,1,90962,4,31,0,3,48505,'Whirling Blades - Target Defias Shadowguard'),
(13,1,90962,5,31,0,3,48417,'Whirling Blades - Target Defias Blood Wizard'),
(13,1,90962,6,31,0,4,0,'Whirling Blades - Target nearby players');
