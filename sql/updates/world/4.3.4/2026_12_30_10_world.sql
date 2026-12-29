-- Grim Batol - normal Ascended packs.
UPDATE `creature_template` SET `ScriptName` = 'npc_gb_ascended' WHERE `entry` IN (39414,39415,40272,40273);

DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN
((76004,'spell_gb_absorb_earth'),(76014,'spell_gb_jagged_rock_shield'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(76004,'spell_gb_absorb_earth'),
(76014,'spell_gb_jagged_rock_shield');

-- Both the channel and the concluding spell must find the matching elemental.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (76004,76029,76036,76068,76095,76097);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,7,76004,31,0,3,39900,'Absorb Earth targets Enslaved Rock Elemental'),
(13,1,76029,31,0,3,39961,'Absorb Water targets Enslaved Water Spirit'),
(13,2,76036,31,0,3,39961,'Water Infused Blades consumes Enslaved Water Spirit'),
(13,7,76068,31,0,3,39892,'Absorb Fire targets Enslaved Burning Ember'),
(13,1,76095,31,0,3,40269,'Absorb Thunder targets Enslaved Thunder Spirit'),
(13,2,76097,31,0,3,40269,'Lightning Cloud consumes Enslaved Thunder Spirit');
