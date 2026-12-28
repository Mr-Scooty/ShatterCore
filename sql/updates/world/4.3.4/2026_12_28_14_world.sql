-- The Pit of Scales. Tahet remains a quest giver for players who abandon
-- the auto-accepted quest. His gossip starts the fight after acceptance.
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_tahet' WHERE `entry`=46496;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_caimas' WHERE `entry`=46276;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_young_crocolisk' WHERE `entry` IN (46279,46477);
UPDATE `creature` SET `spawntimesecs`=20 WHERE `id`=46496 AND `map`=1 AND `areaId`=5505;
UPDATE `gameobject` SET `spawntimesecs`=30 WHERE `id`=206112 AND `map`=1 AND `guid` BETWEEN 206157 AND 206165;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_tiny_teeth';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (86569,'spell_uldum_tiny_teeth'),(86593,'spell_uldum_tiny_teeth');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (86594,86747);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,86594,31,5,206112,'Caimas Activate Egg - Croc Eggs'),
(13,1,86747,31,4,0,'Tahet Freed Credit - players in the pit');

DELETE FROM `creature_text` WHERE (`CreatureID`=46276 AND `GroupID` BETWEEN 0 AND 4)
    OR (`CreatureID` IN (46496,46279) AND `GroupID`=0);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,l.chat,100,b.`ID`,l.scene FROM (
    SELECT 46276 npc,0 line,46637 msg,14 chat,'Caimas - Tahet' scene UNION ALL
    SELECT 46276,1,46638,14,'Caimas - Gorebite' UNION ALL
    SELECT 46276,2,46541,14,'Caimas - Khamen and Thartep' UNION ALL
    SELECT 46276,3,46542,14,'Caimas - attack' UNION ALL
    SELECT 46276,4,46546,41,'Caimas - lure onto eggs' UNION ALL
    SELECT 46279,0,46536,41,'Young Crocolisk - jump' UNION ALL
    SELECT 46496,0,46636,12,'Tahet - freed'
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
