-- Mark of Silence uses spell 102726's proc flags (including heals).
-- Only launch one knife per cast even for a multi-target spell.
DELETE FROM `spell_proc` WHERE `SpellId`=102726;
INSERT INTO `spell_proc` (`SpellId`,`SpellPhaseMask`,`Cooldown`) VALUES (102726,1,1000);

-- 108928 and 108929 already have destinations. Land on the safe side of the
-- ramp by the platform after the last gauntlet has been cleared.
DELETE FROM `spell_target_position` WHERE `ID`=108930 AND `EffectIndex`=0;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`) VALUES
(108930,0,940,3594.27,277.80,-120.16,3.25);

-- Explicit entry filters for the spells which use TARGET_UNIT_NEARBY_ENTRY.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (102475,103923,103655,103947);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,102475,0,31,3,54555,'Lava Burst - canyon servitor'),
(13,1,102475,1,31,3,55559,'Lava Burst - crystalline elemental'),
(13,1,102475,2,31,3,55563,'Lava Burst - frozen shard'),
(13,1,102475,3,31,3,54600,'Lava Burst - ledge servitor'),
(13,1,103923,0,31,3,54590,'Lava Burst - Arcurion'),
(13,1,103655,0,31,3,55415,'Mutilate - the downed Life Warden'),
(13,1,103947,0,31,3,55415,'Ancestral Spirit - the downed Life Warden');

-- Twilight Epiphany grants phase 290 for the sparks. Keep the temple,
-- the party, Benedictus and his summons in sight at the same time.
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(5844,169,'Hour of Twilight - retain the base phase during Twilight Epiphany')
ON DUPLICATE KEY UPDATE `Comment`='Hour of Twilight - retain the base phase during Twilight Epiphany';

-- Secondary spells for the Faceless packs, and platform water boundaries.
DELETE FROM `smart_scripts` WHERE `entryorguid`=54646 AND `source_type`=0;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hot_corrupted_slime' WHERE `entry`=54646;
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry`=54646 AND `auras`='102231';
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_hot_faceless_shadows','spell_hot_squeeze_lifeless','spell_benedictus_seaping');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(102983,'spell_hot_faceless_shadows'),(102997,'spell_hot_faceless_shadows'),
(102860,'spell_hot_squeeze_lifeless'),(102861,'spell_hot_squeeze_lifeless'),
(104528,'spell_benedictus_seaping'),(104537,'spell_benedictus_seaping');
