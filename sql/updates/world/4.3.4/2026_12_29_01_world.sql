-- Nahom Must Hold, The Cypher of Keset and The Defense of Nahom
UPDATE `creature_template` SET `ScriptName`='npc_uldum_nahom_salhet' WHERE `entry`=48761;
UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`ScriptName`='npc_uldum_nahom_sergeant' WHERE `entry`=49228;
UPDATE `creature_template` SET `VehicleId`=1308,`unit_flags`=`unit_flags`|2,`ScriptName`='npc_uldum_nahom_camera' WHERE `entry`=45670;
DELETE FROM `creature_template_movement` WHERE `CreatureId`=45670;
INSERT INTO `creature_template_movement` (`CreatureId`,`Ground`,`Swim`,`Flight`,`Rooted`) VALUES (45670,0,0,1,1);

-- Battle-only units. Leave the out-of-combat formation in phase 169 alone.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_nahom_soldier',`DamageModifier`=CASE
    WHEN `entry`=45643 THEN 9
    WHEN `entry`=45679 THEN 1
    WHEN `entry`=45586 THEN 22
    WHEN `entry`=48490 THEN 40
    ELSE 6 END
WHERE `entry` IN (45543,48462,48463,45586,48490,45643,45679);
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|128 WHERE `entry` IN (48313,48466);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_uldum_nahom_order','spell_uldum_nahom_impact');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(85188,'spell_uldum_nahom_order'),(92721,'spell_uldum_nahom_order'),(92728,'spell_uldum_nahom_order'),
(89816,'spell_uldum_nahom_impact'),(90118,'spell_uldum_nahom_impact');

DELETE FROM `creature_text` WHERE (`CreatureID`=48761 AND `GroupID` BETWEEN 0 AND 3) OR (`CreatureID`=49228 AND `GroupID`=0)
    OR (`CreatureID`=45670 AND `GroupID` BETWEEN 0 AND 2);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,l.chat,100,b.`ID`,l.scene FROM (
    SELECT 49228 npc,0 line,50551 msg,12 chat,'Sergeant - reinforcements cut off' scene UNION ALL
    SELECT 48761,0,50554,12,'Salhet - dismiss sergeant' UNION ALL
    SELECT 48761,1,50555,12,'Salhet - hold Nahom' UNION ALL
    SELECT 48761,2,50568,12,'Salhet - cypher' UNION ALL
    SELECT 48761,3,50550,12,'Salhet - temple power' UNION ALL
    SELECT 45670,0,48694,41,'Nahom - champions' UNION ALL
    SELECT 45670,1,48695,41,'Nahom - archers' UNION ALL
    SELECT 45670,2,48699,41,'Nahom - Sun''s Radiance'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
