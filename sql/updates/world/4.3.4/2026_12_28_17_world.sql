-- Salhet the Tactician
UPDATE `creature_template` SET `ScriptName`='npc_uldum_salhet_tactician' WHERE `entry`=48237;
UPDATE `gossip_menu_option` SET `OptionType`=1,`OptionNpcFlag`=1 WHERE `MenuID`=12408 AND `OptionID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=12408 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(15,12408,0,9,28277,'Salhet - command the lions');

-- Keep the vehicle's original Move, Fierce Roar and Claw Flurry buttons.
UPDATE `creature_template` SET `VehicleId`=1308,`unit_flags`=`unit_flags` | 2,`ScriptName`='npc_uldum_lion_camera' WHERE `entry`=48171;
DELETE FROM `creature_template_movement` WHERE `CreatureId`=48171;
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES (48171,0,0,1,1);
UPDATE `creature_template` SET `ScriptName`='npc_uldum_lion_battle' WHERE `entry` IN (48169,48199,48209);
UPDATE `creature_template` SET `DamageModifier`=16 WHERE `entry`=48169;
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_move_lions','spell_uldum_fierce_roar');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (89570,'spell_uldum_move_lions'),(89600,'spell_uldum_fierce_roar');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (89600,92796);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,89600,31,3,48169,'Fierce Roar - Salhet''s Lions'),
(13,1,92796,31,3,48169,'Claw Flurry - Salhet''s Lions');

DELETE FROM `creature_text` WHERE `CreatureID`=48171 AND `GroupID` BETWEEN 0 AND 3;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48171,l.line,0,b.`Text`,41,100,b.`ID`,l.scene FROM (
    SELECT 0 line,48400 msg,'Salhet - Move' scene UNION ALL
    SELECT 1,48401,'Salhet - left flank' UNION ALL
    SELECT 2,48415,'Salhet - right flank' UNION ALL
    SELECT 3,48409,'Salhet - both flanks'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
