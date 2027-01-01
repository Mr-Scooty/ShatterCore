-- Alysrazor. The attackable rolling meteor and its invisible cover marker
-- have distinct entries. 54051 is the 25-player variant of 53489.
UPDATE `creature_template` SET `ScriptName` = 'npc_alysrazor_molten_meteor' WHERE `entry` = 53489;
UPDATE `creature_template` SET `ScriptName` = '', `unit_flags` = `unit_flags` | 33554434 WHERE `entry` = 53784;
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_alysrazor_ignition'
    OR (`ScriptName` = 'spell_alysrazor_barrel_roll' AND `spell_id` IN (100716,100717,100730,100731,100734,100735))
    OR (`ScriptName` = 'spell_alysrazor_firestorm_damage' AND `spell_id` IN (101665,101666));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(100716,'spell_alysrazor_barrel_roll'),
(100717,'spell_alysrazor_barrel_roll'),
(100730,'spell_alysrazor_barrel_roll'),
(100731,'spell_alysrazor_barrel_roll'),
(100734,'spell_alysrazor_barrel_roll'),
(100735,'spell_alysrazor_barrel_roll'),
(101665,'spell_alysrazor_firestorm_damage'),
(101666,'spell_alysrazor_firestorm_damage');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `ConditionTypeOrReference` = 31 AND `ConditionValue1` = 4
    AND `SourceEntry` IN (100716,100717,100730,100731,101659,101660,101662,101663,100740,100741,100734,100735,99558,99274,100745,101665,101666);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,3,100716,31,4,'Brushfire - Players (10H)'),
(13,3,100717,31,4,'Brushfire - Players (25H)'),
(13,3,100730,31,4,'Incendiary Cloud - Players (10H)'),
(13,3,100731,31,4,'Incendiary Cloud - Players (25H)'),
(13,5,101659,31,4,'Firestorm - Players (10H)'),
(13,5,101660,31,4,'Firestorm - Players (25H)'),
(13,1,101662,31,4,'Firestorm pulse - Players (10H)'),
(13,1,101663,31,4,'Firestorm pulse - Players (25H)'),
(13,1,100740,31,4,'Blazing Buffet - Players (10H)'),
(13,1,100741,31,4,'Blazing Buffet - Players (25H)'),
(13,3,100734,31,4,'Fiery Tornado - Players (10H)'),
(13,3,100735,31,4,'Fiery Tornado - Players (25H)'),
(13,1,99558,31,4,'Meteoric Impact - Players'),
(13,3,99274,31,4,'Molten Meteor - Players'),
(13,1,100745,31,4,'Firestorm - Exposed players'),
(13,1,101665,31,4,'Firestorm - Exposed players (10H)'),
(13,1,101666,31,4,'Firestorm - Exposed players (25H)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (100734,100735,99274)
    AND `ConditionTypeOrReference` = 1 AND `ConditionValue1` = `SourceEntry`;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(13,3,100734,1,100734,1,1,'Fiery Tornado - Respect hit interval (10H)'),
(13,3,100735,1,100735,1,1,'Fiery Tornado - Respect hit interval (25H)'),
(13,3,99274,1,99274,0,1,'Molten Meteor - Respect hit interval');
