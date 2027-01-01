-- Firelands trash. Keep the existing Shannox death counter (event 90).
-- 0x02 and 0x04 select normal 10 and 25. Retain the previous heroic events.
UPDATE `creature_template` SET `AIName` = 'SmartAI'
WHERE `entry` IN (53622,53630,54144,54145) AND `AIName` = '' AND `ScriptName` = '';
UPDATE `smart_scripts` SET `event_flags` = 24 WHERE `source_type` = 0 AND `event_flags` = 30
    AND ((`entryorguid` = 53635 AND `id` IN (1,2)) OR (`entryorguid` = 53642 AND `id` = 0));
UPDATE `smart_scripts` SET `event_flags` = 25 WHERE `source_type` = 0 AND `event_flags` = 31
    AND `entryorguid` = 53187 AND `id` = 3;

-- A cleave is split between the players who are in front of the Overseer.
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES (100431,8)
ON DUPLICATE KEY UPDATE `attributes` = `attributes` | 8;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_firelands_raise_lava','spell_firelands_ignite_elemental','spell_firelands_fiery_torment');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(99503,'spell_firelands_raise_lava'),
(99916,'spell_firelands_ignite_elemental'),
(100799,'spell_firelands_fiery_torment');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 3
    AND ((`SourceEntry` = 99503 AND `ConditionValue2` = 53585) OR (`SourceEntry` = 99993 AND `ConditionValue2` = 53127));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,99503,31,3,53585,'Lava Wielder - Raise Lava only on Lava stalkers'),
(13,2,99993,31,3,53127,'Fire Scorpion - Fiery Blood vulnerability on nearby scorpions');

-- For SmartAI conditions the event ID is one less than SourceGroup.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0
    AND ((`SourceEntry` = 53619 AND `SourceGroup` IN (41,42)) OR (`SourceEntry` = 53901 AND `SourceGroup` = 41));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(22,41,53619,1,1,99574,0,0,'Druid of the Flame - Reckless Leap in Cat Form'),
(22,42,53619,1,1,99574,0,1,'Druid of the Flame - Kneel to the Flame in humanoid form'),
(22,41,53901,29,1,53187,40,1,'Unstable Magma - Awaken only after the last nearby Animator dies');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `id` BETWEEN 40 AND 49
    AND `entryorguid` IN (53094,53095,53096,53116,53119,53120,53121,53127,53128,53129,53130,53134,53141,53167,53185,53187,53188,53206,53244,53545,53575,53616,53617,53619,53622,53630,53635,53639,53642,53732,53901,54143,54144,54145,54161);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(53094,0,40,0,0,6,5000,8000,16000,20000,11,100418,0,1,0,0,'Fire Turtle - Flame Breath'),
(53094,0,41,0,0,6,12000,16000,25000,30000,11,100842,0,1,0,0,'Fire Turtle - Shell Shield'),
(53095,0,40,0,0,6,5000,8000,16000,20000,11,100418,0,1,0,0,'Fire Turtle - Flame Breath'),
(53095,0,41,0,0,6,12000,16000,25000,30000,11,100842,0,1,0,0,'Fire Turtle - Shell Shield'),
(53096,0,40,0,0,6,7000,12000,22000,27000,11,100263,0,1,0,0,'Fire Turtle Hatchling - Shell Spin'),
(53119,0,40,0,0,6,6000,10000,18000,23000,11,99610,0,1,0,0,'Flamewaker Forward Guard - Shockwave'),
(53120,0,40,0,0,6,3000,5000,8000,12000,11,99695,0,5,0,1,'Flamewaker Pathfinder - Flaming Spear'),
(53121,0,40,0,14,6,25000,35,8000,12000,11,99618,0,7,0,0,'Flamewaker Cauterizer - Cauterize injured ally'),
(53639,0,40,0,14,6,25000,35,8000,12000,11,99618,0,7,0,0,'Flamewaker Cauterizer - Cauterize injured ally'),
(53127,0,40,0,6,6,0,0,0,0,11,99993,2,1,0,0,'Fire Scorpion - Fiery Blood on death'),
(53128,0,40,0,4,6,0,0,0,0,11,99812,2,1,0,0,'Giant Fire Scorpion - Flame Pincers'),
(53129,0,40,0,25,6,0,0,0,0,21,0,0,1,0,0,'Lava Dweller - Remain in the lava'),
(53129,0,41,0,0,6,1000,3000,5000,7000,11,97306,0,2,0,0,'Lava Dweller - Lava Spit'),
(53130,0,40,0,25,6,0,0,0,0,21,0,0,1,0,0,'Lava Dweller - Remain in the lava'),
(53130,0,41,0,0,6,1000,3000,5000,7000,11,100516,0,2,0,0,'Lava Dweller - Lava Spit'),
(53134,0,40,0,0,6,10000,15000,24000,30000,11,99692,0,1,0,0,'Ancient Core Hound - Terrifying Roar'),
(53134,0,41,0,0,6,16000,22000,27000,33000,11,99693,0,2,0,0,'Ancient Core Hound - Dinner Time'),
(53134,0,42,0,0,6,4000,7000,16000,21000,11,99736,0,1,0,0,'Ancient Core Hound - Flame Breath'),
(53141,0,40,0,0,6,4000,7000,10000,16000,11,100012,0,5,0,1,'Molten Surger - Surge'),
(53167,0,40,0,0,6,10000,15000,20000,25000,11,101166,0,5,0,1,'Unbound Pyrelord - Ignite'),
(53167,0,41,0,2,7,0,80,0,0,11,99916,2,1,0,0,'Unbound Pyrelord - Ignite Elemental at 80%'),
(53167,0,42,0,2,7,0,60,0,0,11,99916,2,1,0,0,'Unbound Pyrelord - Ignite Elemental at 60%'),
(53167,0,43,0,2,7,0,40,0,0,11,99916,2,1,0,0,'Unbound Pyrelord - Ignite Elemental at 40%'),
(53167,0,44,0,2,7,0,20,0,0,11,99916,2,1,0,0,'Unbound Pyrelord - Ignite Elemental at 20%'),
(53732,0,40,41,25,6,0,0,0,0,28,99916,0,1,0,0,'Unbound Smoldering Elemental - Reset transformation'),
(53732,0,41,0,61,6,0,0,0,0,28,99918,0,1,0,0,'Unbound Smoldering Elemental - Reset fire aura'),
(53732,0,42,0,8,6,99916,0,0,0,11,99918,2,1,0,0,'Unbound Smoldering Elemental - Blazing Flame after ignition'),
(53116,0,40,0,4,6,0,0,0,0,11,99918,2,1,0,0,'Unbound Blazing Elemental - Blazing Flame'),
(53185,0,40,0,0,6,4000,7000,10000,13000,11,100431,0,1,0,0,'Flamewaker Overseer - Flaming Cleave'),
(53187,0,40,0,38,7,0,1,0,0,11,100742,2,1,0,0,'Flamewaker Animator - Defensive Casting on pull'),
(53187,0,41,0,8,6,100423,0,0,0,28,100742,0,1,0,0,'Flamewaker Animator - Drop defenses when motivated'),
(53187,0,42,0,6,6,0,0,0,0,45,1,1,19,53901,40,'Flamewaker Animator - Notify Unstable Magma'),
(53188,0,40,0,0,6,6000,8000,15000,20000,11,100423,0,19,53187,60,'Flamewaker Subjugator - Burning Motivation'),
(53901,0,40,41,38,6,1,1,0,0,28,100410,0,1,0,0,'Unstable Magma - End Stabilized'),
(53901,0,41,42,61,6,0,0,0,0,19,2147745792,0,1,0,0,'Unstable Magma - Remove stun and immunity'),
(53901,0,42,0,61,6,0,0,0,0,38,0,0,1,0,0,'Unstable Magma - Engage raid'),
(53901,0,43,0,0,6,2000,4000,7000,10000,11,100516,0,2,0,0,'Unstable Magma - Lava Spit'),
(53901,0,44,45,25,6,0,0,0,0,18,2147745792,0,1,0,0,'Unstable Magma - Reset stun and immunity'),
(53901,0,45,0,61,6,0,0,0,0,75,100410,0,1,0,0,'Unstable Magma - Reset Stabilized'),
(53206,0,40,0,0,6,2000,6000,9000,12000,11,100057,0,2,0,0,'Hell Hound - Rend Flesh'),
(53244,0,40,0,0,6,6000,12000,15000,20000,11,99800,0,5,0,1,'Flamewaker Trainee - Ensnare'),
(53244,0,41,0,0,6,2000,5000,10000,13000,11,99695,0,5,0,1,'Flamewaker Trainee - Flaming Spear'),
(53635,0,40,0,0,6,5000,8000,10000,14000,11,99974,0,1,0,0,'Cinderweb Drone - Burning Acid'),
(53635,0,41,0,0,6,1000,1000,1000,1000,11,99316,2,19,53631,4,'Cinderweb Drone - Eat a nearby Spiderling'),
(53635,0,42,0,31,6,99316,0,0,0,11,100634,2,1,0,0,'Cinderweb Drone - Consume after eating a Spiderling'),
(53642,0,40,0,0,6,3000,5000,3000,5000,11,99647,0,5,0,1,'Cinderweb Spinner - Burning Acid'),
(53616,0,40,0,0,6,5000,8000,15000,20000,11,99567,0,5,0,1,'Kar the Everburning - Soul Burn'),
(53616,0,41,0,0,6,2000,4000,12000,15000,11,99601,0,5,0,1,'Kar the Everburning - Summon Fire Elementals'),
(53616,0,42,0,6,6,0,0,0,0,11,99575,2,1,0,0,'Kar the Everburning - Summon Lava Spawn on death'),
(53630,0,40,0,54,6,0,0,0,0,38,0,0,1,0,0,'Unstable Pyrelord - Engage raid on summon'),
(53622,0,40,0,54,6,0,0,0,0,38,0,0,1,0,0,'Lava Spawn - Engage raid on summon'),
(54161,0,40,0,0,6,3000,5000,13000,16000,11,100795,0,1,0,0,'Flame Archon - Flame Torrent'),
(54161,0,41,0,0,6,9000,13000,25000,30000,11,100797,0,1,0,0,'Flame Archon - Fiery Torment'),
(54143,0,40,0,0,6,10000,13000,20000,24000,11,100724,0,1,0,0,'Molten Flamefather - Earthquake'),
(54143,0,41,0,0,6,4000,6000,20000,24000,11,100728,0,1,0,0,'Molten Flamefather - Magma Conduit'),
(54145,0,40,41,54,6,0,0,0,0,8,0,0,1,0,0,'Magma Conduit - Stay in place'),
(54145,0,41,0,61,6,0,0,0,0,11,100746,2,1,0,0,'Magma Conduit - Summon Magmakin'),
(54144,0,40,0,54,6,0,0,0,0,38,0,0,1,0,0,'Magmakin - Engage raid on summon'),
(54144,0,41,0,9,7,0,3,1000,1000,11,100755,2,1,0,0,'Magmakin - Eruption on contact'),
(53619,0,40,0,0,6,5000,9000,13000,17000,11,99629,0,5,0,1,'Druid of the Flame - Reckless Leap'),
(53619,0,41,0,10,6,0,65,2500,2500,11,99705,0,1,0,0,'Druid of the Flame - Kneel to the Flame until engaged'),
(53619,0,42,0,34,6,16,1004,0,0,11,99646,2,1,0,0,'Druid of the Flame - Stun on landing'),
(53575,0,40,0,0,6,3000,5000,17000,17000,11,99503,0,1,0,0,'Lava Wielder - Raise Lava'),
(53545,0,40,0,25,6,0,0,0,0,21,0,0,1,0,0,'Molten Wyrm - Stay in lava'),
(53545,0,41,0,9,6,8,100,3000,4000,11,99613,0,2,0,0,'Molten Wyrm - Molten Blast outside melee'),
(53617,0,40,0,25,6,0,0,0,0,21,0,0,1,0,0,'Molten Wyrm - Stay in lava'),
(53617,0,41,0,9,6,8,100,3000,4000,11,99613,0,2,0,0,'Molten Wyrm - Molten Blast outside melee'),
(53545,0,42,0,0,6,5000,7000,16000,16000,11,99575,0,1,0,0,'Molten Spewer - Summon Lava Spawn'),
(53617,0,42,0,0,6,3000,5000,15500,15500,11,99579,0,5,0,1,'Molten Erupter - Molten Bolt');
