-- Restore the optional enemies, red cauldron and archaeology interactions on map 859.
-- The creatures' heroic stats and loot references come from their difficulty entries.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN
(52079, 52081, 52087, 52364, 52379, 52392, 52405, 52413, 52414, 52418, 52422, 52438, 52440, 52442);
-- The Master Chef has no separate heroic template. Use the other Gurubashi melee trash tuning.
UPDATE `creature_template` SET `DamageModifier` = 60 WHERE `entry` = 52392 AND `DamageModifier` = 1;

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN
(52079, 52081, 52087, 52364, 52379, 52392, 52405, 52413, 52414, 52418, 52422, 52438, 52440, 52442);
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `event_type`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param2`, `comment`) VALUES
(52079, 0, 0, 9, 100, 0, 8, 25, 12000, 15000, 11, 35570, 0, 2, 0, 'Gurubashi Bloodrager - At range - Charge'),
(52079, 0, 1, 0, 100, 0, 2000, 4000, 6000, 9000, 11, 77558, 0, 2, 0, 'Gurubashi Bloodrager - In combat - Bloody Strike'),
(52081, 0, 0, 4, 100, 0, 0, 0, 0, 0, 11, 96486, 0, 1, 0, 'Gurubashi Cauldron-Mixer - On aggro - Drain Red Cauldron'),
(52081, 0, 1, 0, 100, 0, 5000, 6000, 2500, 2500, 11, 97609, 64, 2, 0, 'Gurubashi Cauldron-Mixer - In combat - Bubbling Mixture'),
(52081, 0, 2, 0, 100, 0, 10000, 10500, 20000, 20500, 11, 97387, 0, 1, 0, 'Gurubashi Cauldron-Mixer - In combat - Crush Herbs'),
(52081, 0, 3, 0, 100, 0, 4000, 5000, 12000, 15000, 11, 96413, 0, 5, 1, 'Gurubashi Cauldron-Mixer - In combat - Gout of Flame'),
(52087, 0, 0, 0, 100, 0, 4000, 6000, 8000, 11000, 11, 3234, 0, 2, 0, 'Zanzil Mindslave - In combat - Disease Touch'),
(52364, 0, 0, 0, 100, 0, 2000, 12000, 10000, 15000, 11, 96860, 0, 1, 0, 'Ritual Tiki Mask - In combat - Tiki Burn'),
(52379, 0, 0, 0, 100, 0, 2000, 4000, 6000, 8000, 11, 8257, 0, 2, 0, 'Venomtip Needler - In combat - Venom Sting'),
(52392, 0, 0, 0, 100, 0, 3000, 5000, 8000, 11000, 11, 79554, 0, 2, 0, 'Gurubashi Master Chef - In combat - Fish Slap'),
(52392, 0, 1, 0, 100, 0, 6000, 8000, 12000, 16000, 11, 81252, 0, 5, 1, 'Gurubashi Master Chef - In combat - Full of Meat'),
(52392, 0, 2, 0, 100, 0, 10000, 13000, 18000, 23000, 11, 79175, 0, 2, 0, 'Gurubashi Master Chef - In combat - Slap & Chop'),
(52405, 0, 0, 0, 100, 0, 7000, 9000, 16000, 20000, 11, 84832, 0, 2, 0, 'Mor''Lek the Dismantler - In combat - Dismantle'),
(52413, 0, 0, 0, 100, 0, 3000, 5000, 13000, 17000, 11, 76594, 0, 2, 0, 'Zulian Gnasher - In combat - Rend'),
(52413, 0, 1, 0, 100, 0, 5000, 8000, 11000, 14000, 11, 3604, 0, 2, 0, 'Zulian Gnasher - In combat - Tendon Rip'),
(52414, 0, 0, 4, 100, 0, 0, 0, 0, 0, 28, 84186, 0, 1, 0, 'Tor-Tun - On aggro - Wake up'),
(52414, 0, 1, 0, 100, 0, 4000, 6000, 12000, 15000, 11, 79840, 0, 1, 0, 'Tor-Tun - In combat - Harden'),
(52418, 0, 0, 0, 100, 0, 5000, 8000, 12000, 16000, 11, 97226, 0, 1, 0, 'Lost Offspring of Gahz''ranka - In combat - Frost Breath'),
(52418, 0, 1, 0, 100, 0, 3000, 5000, 8000, 12000, 11, 3391, 0, 1, 0, 'Lost Offspring of Gahz''ranka - In combat - Thrash'),
(52422, 0, 0, 0, 100, 0, 5000, 8000, 9000, 13000, 11, 16856, 0, 2, 0, 'Kaulema the Mover - In combat - Mortal Strike'),
(52438, 0, 0, 4, 100, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 'Mortaxx - On aggro - Talk'),
(52438, 0, 1, 0, 100, 0, 8000, 12000, 18000, 22000, 11, 85966, 0, 1, 0, 'Mortaxx - In combat - Psychic Scream'),
(52440, 0, 0, 4, 100, 0, 0, 0, 0, 0, 28, 97014, 0, 1, 0, 'Gub - On aggro - Stop fishing'),
(52440, 0, 1, 0, 100, 0, 5000, 8000, 15000, 18000, 11, 91054, 0, 1, 0, 'Gub - In combat - Frenzy'),
(52442, 0, 0, 0, 100, 0, 2000, 4000, 5000, 7000, 11, 5416, 0, 2, 0, 'Florawing Hive Queen - In combat - Venom Sting'),
(52442, 0, 1, 0, 100, 0, 8000, 11000, 16000, 20000, 11, 34392, 0, 1, 0, 'Florawing Hive Queen - In combat - Stinger Rage');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 96486 AND `SourceGroup` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(13, 1, 96486, 31, 5, 208313, 'Drain Red Cauldron - Target Zanzil''s Cauldron of Burning Blood');

DELETE FROM `creature_loot_template` WHERE `Entry` = 52438 AND `Item` = 52722;
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Chance`, `Comment`) VALUES
(52438, 52722, 100, 'Mortaxx - Maelstrom Crystal');

-- Zanza points archaeologists to the Cache. The separate Voodoo Pile uses a Troll Tablet.
UPDATE `creature_template` SET `gossip_menu_id` = 12764 WHERE `entry` = 52429;
UPDATE `gameobject_template` SET `ScriptName` = 'go_zulgurub_voodoo_pile' WHERE `entry` = 208550;
UPDATE `creature_template` SET `ScriptName` = 'npc_zulgurub_young_gurubashi_raptor' WHERE `entry` = 53126;
UPDATE `quest_template_addon` SET `RequiredSkillPoints` = 425 WHERE `ID` = 29262 AND `RequiredSkillID` = 794;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` = 29262 AND `ConditionTypeOrReference` = 13 AND `ConditionValue1` = 8;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(19, 29262, 13, 8, 0, 'Zul''Gurub Voodoo - Only one offering per instance');

-- The aura and its procs belong to the drinker. These spells require a friendly unit caster.
UPDATE `gameobject_template` SET `Data6` = 1 WHERE `type` = 22 AND `entry` IN (208313, 208314, 208315);
