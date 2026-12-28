-- Fashionism. Each of the four dressed models has a matching stripped
-- model in CreatureDisplayInfoExtra. Keep the original despawn sequence.
UPDATE `smart_scripts` SET `action_param1`=CASE `entryorguid` WHEN 47213 THEN 87984 WHEN 47216 THEN 87986 WHEN 47219 THEN 87987 END,
    `comment`='Dead Trooper - On spellclick - Remove uniform'
WHERE `source_type`=0 AND `entryorguid` IN (47213,47216,47219) AND `id`=1 AND `action_type`=11;
DELETE FROM `conditions` WHERE
    (`SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (47207,47213,47216,47219) AND `SourceEntry`=87975) OR
    (`SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (47207,47213,47216,47219));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`)
SELECT 18,`entry`,87975,9,27941,'Dead Trooper - Require Fashionism in progress' FROM `creature_template` WHERE `entry` IN (47207,47213,47216,47219);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`)
SELECT 22,1,`entry`,35,1,5,4,'Dead Trooper - Remove the uniform at close range' FROM `creature_template` WHERE `entry` IN (47207,47213,47216,47219);
DELETE FROM `spell_area` WHERE `spell`=87981 AND `area`=5606;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (87981,5606,27941,8,3);

-- The two assignments for Schnottz and the uniforms for Belloc must
-- all be handed in before the landing can move to the next phase.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceEntry`=27950 AND `ConditionTypeOrReference`=8 AND `ConditionValue1` IN (27941,27942,27943);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(19,27950,8,27941,'Gobbles! - Require Fashionism'),
(19,27950,8,27942,'Gobbles! - Require Idolatry'),
(19,27950,8,27943,'Gobbles! - Require Angered Spirits');
