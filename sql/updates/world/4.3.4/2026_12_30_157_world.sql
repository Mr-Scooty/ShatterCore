-- Mystery Toxin is a non-selectable trigger. PC/NPC immunity also blocks its outgoing harmful spells.
UPDATE `creature_template` SET `unit_flags` = (`unit_flags` & ~768) | 33554432 WHERE `entry` = 50522;

-- Poisonous Mixture selects one destination, then splashes all enemies in the four-yard impact area.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (93697,93704) AND `ScriptName` = 'spell_walden_conjure_poisonous_mixture';
DELETE FROM `spell_script_names` WHERE (`spell_id` = 93617 AND `ScriptName` = 'spell_walden_toxic_coagulant_targets')
    OR (`spell_id` = 93573 AND `ScriptName` = 'spell_walden_toxic_catalyst_periodic');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(93617,'spell_walden_toxic_coagulant_targets'),
(93573,'spell_walden_toxic_catalyst_periodic');
