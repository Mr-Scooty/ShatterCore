-- Zephyr affects Anshal as well as surviving Ravenous Creepers.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 7 AND `SourceEntry` IN (84651,93117) AND `ElseGroup` = 1 AND `ConditionTypeOrReference` = 31 AND `ConditionValue2` = 45870;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ScriptName`,`Comment`) VALUES
(13,7,84651,1,31,3,45870,'','Zephyr (10 normal) - Target Anshal'),
(13,7,93117,1,31,3,45870,'','Zephyr (25 normal) - Target Anshal');

DELETE FROM `spell_script_names` WHERE `spell_id` = 84610 AND `ScriptName` = 'spell_totfw_jet_stream_jump';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (84610,'spell_totfw_jet_stream_jump');

-- 25 normal was using the default multiplier instead of the Creeper
-- melee tuning shared by the other raid sizes.
UPDATE `creature_template` SET `DamageModifier` = 10 WHERE `entry` = 50100 AND `DamageModifier` = 1;
