-- Zul'Gurub, map 859. The four genuine artifacts unlock one Cache encounter.
DELETE FROM `creature` WHERE `map` = 859 AND `guid` = 284814 AND `id` = 52271;
UPDATE `creature_template` SET `ScriptName` = 'npc_zulgurub_ancient_artifact', `npcflag` = `npcflag` | 1
WHERE `entry` IN (52446, 52449, 52450, 52451, 52452, 52453, 52454, 52455);
UPDATE `creature_template_addon` SET `auras` = NULL WHERE `entry` IN (52446, 52450, 52452, 52454) AND `auras` = '97040';

DELETE FROM `npc_text` WHERE `ID` IN (17953, 17954);
INSERT INTO `npc_text` (`ID`, `text0_0`, `BroadcastTextID0`, `Probability0`)
SELECT IF(`ID` = 51289, 17953, 17954), `Text`, `ID`, 1 FROM `broadcast_text` WHERE `ID` IN (51289, 51291);
DELETE FROM `gossip_menu` WHERE `MenuID` = 12766;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES (12766, 17953);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 12766;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`)
SELECT 12766, 0, 0, `Text`, `ID`, 1, 1 FROM `broadcast_text` WHERE `ID` = 51290;

UPDATE `creature_template` SET `ScriptName` = 'boss_grilek', `DamageModifier` = 65 WHERE `entry` = 52258;
UPDATE `creature_template` SET `ScriptName` = 'boss_renataki', `DamageModifier` = 90 WHERE `entry` = 52269;
UPDATE `creature_template` SET `ScriptName` = 'boss_hazzarah', `DamageModifier` = 65 WHERE `entry` = 52271;
UPDATE `creature_template` SET `ScriptName` = 'boss_wushoolay', `DamageModifier` = 65 WHERE `entry` = 52286;
UPDATE `creature_template` SET `ScriptName` = 'npc_hazzarah_nightmare_illusion' WHERE `entry` = 52284;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_hazzarah_sleep', 'spell_renataki_thousand_blades', 'spell_wushoolay_lightning_rush');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(96654, 'spell_hazzarah_sleep'),
(96644, 'spell_renataki_thousand_blades'),
(96645, 'spell_renataki_thousand_blades'),
(96697, 'spell_wushoolay_lightning_rush');

-- Keep the localized lines and their corresponding audio together.
DELETE FROM `creature_text` WHERE `CreatureID` IN (52258, 52269, 52271, 52286);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Type`, `Probability`, `Text`, `BroadcastTextId`) VALUES
(52258, 0, 0, 14, 100, '', 51909),
(52258, 1, 0, 14, 100, '', 51912),
(52258, 1, 1, 14, 100, '', 51913),
(52258, 2, 0, 14, 100, '', 51910),
(52258, 2, 1, 14, 100, '', 51911),
(52258, 3, 0, 14, 100, '', 51916),
(52258, 4, 0, 14, 100, '', 51914),
(52258, 4, 1, 14, 100, '', 51915),
(52269, 0, 0, 14, 100, '', 51925),
(52269, 1, 0, 14, 100, '', 51928),
(52269, 1, 1, 14, 100, '', 51929),
(52269, 1, 2, 14, 100, '', 51930),
(52269, 2, 0, 14, 100, '', 51926),
(52269, 2, 1, 14, 100, '', 51927),
(52269, 3, 0, 14, 100, '', 51933),
(52269, 4, 0, 14, 100, '', 51931),
(52269, 4, 1, 14, 100, '', 51932),
(52271, 0, 0, 14, 100, '', 51917),
(52271, 1, 0, 14, 100, '', 51920),
(52271, 1, 1, 14, 100, '', 51921),
(52271, 1, 2, 14, 100, '', 51922),
(52271, 2, 0, 14, 100, '', 51918),
(52271, 2, 1, 14, 100, '', 51919),
(52271, 3, 0, 14, 100, '', 51923),
(52286, 0, 0, 14, 100, '', 51947),
(52286, 1, 0, 14, 100, '', 51949),
(52286, 1, 1, 14, 100, '', 51950),
(52286, 1, 2, 14, 100, '', 51951),
(52286, 1, 3, 14, 100, '', 51952),
(52286, 2, 0, 14, 100, '', 51954),
(52286, 2, 1, 14, 100, '', 51956),
(52286, 3, 0, 14, 100, '', 51953);
UPDATE `creature_text` AS c JOIN `broadcast_text` AS b ON c.`BroadcastTextId` = b.`ID`
SET c.`Text` = b.`Text`, c.`Sound` = b.`SoundEntriesID`
WHERE c.`CreatureID` IN (52258, 52269, 52271, 52286);

-- One shared epic, one boss-specific epic and the quest bijou for eligible players.
UPDATE `creature_loot_template` SET `Chance` = 0, `GroupId` = IF(`Item` < 69634, 1, 2)
WHERE `Entry` IN (52258, 52269, 52271, 52286) AND `Item` BETWEEN 69630 AND 69641;
UPDATE `creature_loot_template` SET `QuestRequired` = 1
WHERE `Entry` IN (52258, 52269, 52271, 52286) AND `Item` = 69647;
