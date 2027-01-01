-- Heart of Flame. Siphon Essence consumes the corpse aura. The Heart is
-- summoned privately for each surviving bearer of Rage of Ragnaros.
DELETE FROM `spell_script_names` WHERE `spell_id` = 101140 AND `ScriptName` = 'spell_firelands_siphon_essence';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (101140,'spell_firelands_siphon_essence');

UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 54293;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 54293 AND `spell_id` = 101125;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(54293,101125,3,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 54293 AND `SourceEntry` = 101125;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(18,54293,101125,0,9,29307,0,0,'Heart of Flame - Alliance quest active'),
(18,54293,101125,0,2,69848,1,1,'Heart of Flame - No duplicate item'),
(18,54293,101125,1,9,29308,0,0,'Heart of Flame - Horde quest active'),
(18,54293,101125,1,2,69848,1,1,'Heart of Flame - No duplicate item');
