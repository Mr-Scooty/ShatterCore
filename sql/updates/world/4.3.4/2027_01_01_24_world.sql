-- The general Fieroblast script already handles 101223 and its variants.
DELETE FROM `spell_script_names` WHERE `spell_id` = 101223 AND `ScriptName` = 'spell_alysrazor_fieroblast_encounter';

-- Alysrazor. Use the player actually struck by a pulse for the achievement,
-- including damage spells chosen by SpellDifficulty on 25-player normal.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_alysrazor_brushfire_damage','spell_alysrazor_barrel_roll');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(98885,'spell_alysrazor_barrel_roll'),
(100715,'spell_alysrazor_barrel_roll'),
(99427,'spell_alysrazor_barrel_roll'),
(100729,'spell_alysrazor_barrel_roll'),
(99794,'spell_alysrazor_barrel_roll'),
(99816,'spell_alysrazor_barrel_roll'),
(100733,'spell_alysrazor_barrel_roll');

-- Restrict only the area-entry effects, leaving the self auras on the caster.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 4
    AND `SourceEntry` IN (98885,100715,99427,100729,99461,99565,99605,101658,99606,99757,100739,99794,99816,100733,101410);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,3,98885,31,4,'Brushfire - Players'),
(13,3,100715,31,4,'Brushfire - Players (25)'),
(13,3,99427,31,4,'Incendiary Cloud - Players'),
(13,3,100729,31,4,'Incendiary Cloud - Players (25)'),
(13,3,99461,31,4,'Blazing Power - Players'),
(13,7,99565,31,4,'Blazing Power Prevention Aura - Players'),
(13,5,99605,31,4,'Firestorm - Players'),
(13,5,101658,31,4,'Firestorm - Players (25)'),
(13,1,99606,31,4,'Firestorm pulse - Players'),
(13,1,99757,31,4,'Blazing Buffet - Players'),
(13,1,100739,31,4,'Blazing Buffet - Players (25)'),
(13,1,99794,31,4,'Fiery Vortex - Players'),
(13,3,99816,31,4,'Fiery Tornado - Players'),
(13,3,100733,31,4,'Fiery Tornado - Players (25)'),
(13,1,101410,31,4,'Molten Feather Bar - Players');

-- Tornadoes pulse every 300 ms. The one-second dummy aura on effect 1
-- prevents overlapping pulses from damaging the same player every tick.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (99816,100733)
    AND `ConditionTypeOrReference` = 1 AND `ConditionValue1` = `SourceEntry`;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(13,3,99816,1,99816,1,1,'Fiery Tornado - Respect hit interval'),
(13,3,100733,1,100733,1,1,'Fiery Tornado - Respect hit interval (25)');
