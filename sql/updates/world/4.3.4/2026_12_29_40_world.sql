-- Focused Laser uses 92% of the beam target's weapon damage.
UPDATE `creature_template` SET `DamageModifier`=5 WHERE `entry`=46669;

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_supply_restoration';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(23493,'spell_uldum_supply_restoration');
