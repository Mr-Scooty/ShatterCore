-- Vault of the Shadowflame. These 15595 difficulty records already contain
-- the 25-player health modifiers but had no links to the creatures on map 669.
START TRANSACTION;
UPDATE `creature_template` SET `difficulty_entry_1`=CASE `entry`
    WHEN 42764 THEN 49491 WHEN 42767 THEN 49492 WHEN 42768 THEN 49500
    WHEN 42802 THEN 49502 WHEN 42803 THEN 49503 WHEN 46083 THEN 49515 END
WHERE `entry` IN (42764,42767,42768,42802,42803,46083);
-- The second patrol's mongrels still have the placeholder multiplier of 1.
UPDATE `creature_template` SET `DamageModifier`=120 WHERE `entry` IN (46083,49515) AND `DamageModifier`=1;
UPDATE `creature_template` AS d JOIN `creature_template` AS n ON n.`difficulty_entry_1`=d.`entry`
SET d.`minlevel`=n.`minlevel`, d.`maxlevel`=n.`maxlevel`, d.`exp`=n.`exp`, d.`faction`=n.`faction`,
    d.`family`=n.`family`, d.`type`=n.`type`, d.`rank`=n.`rank`,
    d.`unit_flags`=n.`unit_flags`, d.`StaticFlags`=n.`StaticFlags`, d.`StaticFlags2`=n.`StaticFlags2`,
    d.`speed_walk`=n.`speed_walk`, d.`speed_run`=n.`speed_run`, d.`BaseVariance`=n.`BaseVariance`,
    d.`VehicleId`=n.`VehicleId`, d.`HoverHeight`=n.`HoverHeight`, d.`lootid`=n.`lootid`
WHERE n.`entry` IN (42764,42767,42768,42802,42803,46083);

-- A grounded copy tries to chase while airborne and drops Piercing Grip.
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (49491,49492,49500);
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`,`Random`,`InteractionPauseTimer`)
SELECT n.`difficulty_entry_1`,m.`Ground`,m.`Swim`,m.`Flight`,m.`Rooted`,m.`Random`,m.`InteractionPauseTimer`
FROM `creature_template_movement` m JOIN `creature_template` n ON n.`entry`=m.`CreatureId`
WHERE n.`entry` IN (42764,42767,42768);

UPDATE `creature_template_addon` d JOIN `creature_template` n ON n.`difficulty_entry_1`=d.`entry`
JOIN `creature_template_addon` a ON a.`entry`=n.`entry`
SET d.`AnimTier`=a.`AnimTier`, d.`visibilityDistanceType`=a.`visibilityDistanceType`
WHERE n.`entry` IN (42764,42767,42768,42802,42803,46083);

UPDATE `creature_template` SET `ScriptName`='npc_bwd_vault_drake' WHERE `entry` IN (42764,42767,42768);
UPDATE `creature_template` SET `ScriptName`='npc_bwd_drakeadon_mongrel' WHERE `entry` IN (42803,46083);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (42802,43361);
UPDATE `creature_template` SET `flags_extra`=`flags_extra` | 128 WHERE `entry`=43361;

-- Keep Electrical Discharge and Laser Strike. The white Flash Bomb marker
-- warns players before the explosion, which has a 12-yard radius.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=42800 AND `id`=2)
    OR (`entryorguid`=43361 AND `id` IN (0,1)) OR (`entryorguid`=42802 AND `id` IN (0,1)));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(42800,0,2,0,100,6,16000,18000,18000,19000,11,81056,0,5,'Golem Sentry - In combat - Cast Flash Bomb (Normal)'),
(43361,0,0,54,100,7,0,0,0,0,11,81058,2,1,'Flash Bomb - On summon - Show warning (Normal)'),
(43361,0,1,60,100,7,3500,3500,0,0,11,81060,2,1,'Flash Bomb - After 3.5 seconds - Explode (Normal)'),
(42802,0,0,0,100,6,3000,6000,6000,9000,11,80392,0,2,'Drakonid Slayer - In combat - Cast Cleave (Normal)'),
(42802,0,1,0,100,6,8000,11000,12000,15000,11,80390,0,2,'Drakonid Slayer - In combat - Cast Mortal Strike (Normal)');

-- The gripped player casts the vehicle aura, which searches for Maimgor.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=80155;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,80155,31,3,42768,'Piercing Grip - Target Maimgor');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_bwd_mongrel_charge','spell_bwd_ignite_flesh');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(79904,'spell_bwd_mongrel_charge'),(91904,'spell_bwd_mongrel_charge'),(80341,'spell_bwd_ignite_flesh');
COMMIT;
