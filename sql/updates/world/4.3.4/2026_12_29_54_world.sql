-- Doing It The Hard Way. Setesh, the five portal sites, adds and hazards.
UPDATE `creature_template` SET `ScriptName`='boss_setesh' WHERE `entry`=39732;
UPDATE `creature_template` SET `ScriptName`='npc_setesh_chaos_portal' WHERE `entry`=41055;
UPDATE `creature_template` SET `ScriptName`='npc_setesh_chaos_blast' WHERE `entry`=41041;
UPDATE `creature_template` SET `ScriptName`='npc_setesh_chaos_seed' WHERE `entry`=41126;
UPDATE `creature_template` SET `ScriptName`='npc_setesh_reign_of_chaos' WHERE `entry`=41168;
UPDATE `creature_template` SET `ScriptName`='npc_setesh_void_add' WHERE `entry` IN (41148,41208,41212);

DELETE FROM `creature_text` WHERE `CreatureID`=39732 AND `GroupID` BETWEEN 0 AND 3;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`Sound`,`BroadcastTextId`,`comment`)
SELECT 39732,speech.grp,speech.line,bt.`Text`,14,100,bt.`SoundEntriesID`,bt.`ID`,'Setesh'
FROM `broadcast_text` bt JOIN (
    SELECT 44762 AS id,0 AS grp,0 AS line UNION ALL
    SELECT 44766,1,0 UNION ALL
    SELECT 44763,2,0 UNION ALL
    SELECT 44764,2,1 UNION ALL
    SELECT 44765,3,0
) speech ON speech.id=bt.`ID`;

-- These spells have server-side definitions in spell_dbc but no effects.
DELETE FROM `spelleffect_dbc` WHERE `SpellID` IN (77242,77271,77272,79439) AND `EffectIndex`=0;
INSERT INTO `spelleffect_dbc` (`Id`,`Effect`,`EffectChainAmplitude`,`EffectDieSides`,`EffectMiscValue`,`EffectMiscValueB`,`EffectRadiusIndex`,`EffectImplicitTargetA`,`SpellID`,`EffectIndex`,`Comment`) VALUES
(160148,28,1,1,41208,64,0,18,77242,0,'Chaos Portal - Summon Void Sentinel'),
(160149,28,1,1,41148,64,0,18,77271,0,'Chaos Portal - Summon Void Seeker'),
(160150,28,1,1,41212,64,7,41,77272,0,'Chaos Portal - Summon Void Wurm'),
(160151,28,1,1,41212,64,7,44,79439,0,'Chaos Portal - Summon Void Wurm');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_setesh_chaos_blast','spell_setesh_target','spell_setesh_seed_of_chaos','spell_setesh_reign_of_chaos');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(76674,'spell_setesh_chaos_blast'),
(76676,'spell_setesh_target'),
(76784,'spell_setesh_target'),
(76888,'spell_setesh_seed_of_chaos'),
(77061,'spell_setesh_reign_of_chaos');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (76676,76784);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,76676,31,3,41041,'Chaos Blast missile targets Chaos Blast'),
(13,1,76784,31,3,41055,'Channel Chaos Portal targets Chaos Portal');

-- The additional damage from a Seed of Chaos can trigger once every two seconds.
DELETE FROM `spell_proc` WHERE `SpellId` IN (76870,89867);
INSERT INTO `spell_proc` (`SpellId`,`SpellTypeMask`,`SpellPhaseMask`,`Cooldown`) VALUES
(76870,1,2,2000),
(89867,1,2,2000);
