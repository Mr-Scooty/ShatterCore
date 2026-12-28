-- The Fall of Neferset City
-- The Watchers are dormant until Tekahn enters combat. His AI activates
-- both, times their eruptions and restores the statues after an evade.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=47753 AND `id` IN (0,1,2)) OR (`entryorguid`=47810 AND `id`=0));
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_dark_pharaoh_tekahn' WHERE `entry`=47753;
UPDATE `creature_template` SET `AIName`='PassiveAI' WHERE `entry`=47810;
UPDATE `creature_template` SET `VehicleId`=1203,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_fall_of_neferset_camera' WHERE `entry`=49376;
DELETE FROM `creature_text` WHERE (`CreatureID`=47753 AND `GroupID`=0) OR (`CreatureID`=49383 AND `GroupID` IN (0,1));
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT l.npc,l.line,0,b.`Text`,l.chat,100,b.`ID`,'The Fall of Neferset City' FROM (
    SELECT 47753 npc,0 line,48098 msg,12 chat UNION ALL
    SELECT 49383,0,49405,14 UNION ALL
    SELECT 49383,1,49406,14
) l JOIN `broadcast_text` b ON b.`ID`=l.msg;
