-- Malacrass chooses two of four servants for each instance.
DELETE FROM `creature` WHERE `map`=568 AND `id` IN (24240,24242,24244,24246);
UPDATE `creature_template` SET `ScriptName`='npc_malacrass_servant' WHERE `entry` IN (24240,24242,24244,24246);
UPDATE `creature_template` SET `ScriptName`='npc_malacrass_summon' WHERE `entry` IN (24320,52827);
UPDATE `creature_template` SET `ScriptName`='npc_malacrass_snake' WHERE `entry`=24338;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_malacrass_blood_worms','spell_malacrass_unstable_affliction');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(97628,'spell_malacrass_blood_worms'),
(43522,'spell_malacrass_unstable_affliction');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=97630;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,97630,31,3,24239,'Blood Worms - only heal Hex Lord Malacrass');
