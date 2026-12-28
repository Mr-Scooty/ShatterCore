-- I'll Do It By Hand. One isolated encounter per party in the chamber.
UPDATE `creature_template` SET `ScriptName`='npc_uldum_jones_at_pool' WHERE `entry`=48558;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_guardian_of_the_moon',`RegenHealth`=0 WHERE `entry`=48437;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_lunar_crystal' WHERE `entry`=48529;
DELETE FROM `creature_text` WHERE `CreatureID`=48558 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 48558,0,0,`Text`,12,100,`ID`,'Harrison Jones - I''ll Do It By Hand' FROM `broadcast_text` WHERE `ID`=48815;
DELETE FROM `spell_script_names` WHERE `spell_id`=90435 AND `ScriptName`='spell_uldum_lunar_strike';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (90435,'spell_uldum_lunar_strike');
