-- Colossal Guardians (27623). The buried statues wake on click and then attack.
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_orsis_colossus',`npcflag`=`npcflag`|16777216 WHERE `entry` IN (46041,46042);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (46041,46042);
UPDATE `creature` SET `spawntimesecs`=20 WHERE `id` IN (46041,46042) AND `map`=1;
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (46024,46087);
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES
(46024,0,0,1,1),
(46087,0,0,1,1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (46041,46042) AND `spell_id`=85377;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(46041,85377,0,0),
(46042,85377,0,0);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (46041,46042) AND `SourceEntry`=85377)
    OR (`SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=85843);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(18,46041,85377,9,27623,0,0,'Colossus of the Sun - Colossal Guardians active'),
(18,46041,85377,2,61971,1,1,'Colossus of the Sun - still needs its stone'),
(18,46042,85377,9,27623,0,0,'Colossus of the Moon - Colossal Guardians active'),
(18,46042,85377,2,61970,1,1,'Colossus of the Moon - still needs its stone'),
(13,1,85843,31,4,0,0,'Sand Burst - nearby players'),
(13,1,85843,9,27623,0,0,'Sand Burst - players on Colossal Guardians');

DELETE FROM `creature_text` WHERE `CreatureID` IN (46041,46042) AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT `entry`,0,0,`Text`,14,100,`ID`,'Colossal Guardians - on activation' FROM `creature_template` CROSS JOIN `broadcast_text`
WHERE `entry` IN (46041,46042) AND `ID`=46126;
