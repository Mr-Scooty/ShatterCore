-- Gobbles! The phase on 88111 already supplies phase 312. Do not
-- add it a second time when entering the area or refreshing conditions.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=312 AND `SourceEntry`=5602;
DELETE FROM `phase_area` WHERE `AreaId`=5602 AND `PhaseId`=312;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_gobbles_phase';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (88111,'spell_uldum_gobbles_phase');
DELETE FROM `spell_area` WHERE `spell`=88111 AND `area`=5602;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (88111,5602,27950,10,2);
UPDATE `quest_template` SET `Flags`=`Flags`|0x00400000 WHERE `ID`=27950;
UPDATE `creature_text` t JOIN `broadcast_text` b ON b.`ID`=t.`BroadcastTextId`
SET t.`Text`=b.`Text` WHERE t.`CreatureID`=47249 AND t.`GroupID`=3 AND t.`BroadcastTextId`=47385;

-- The post-battle camp was active for every visitor to the landing.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=325 AND `SourceEntry`=5602;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(26,325,5602,47,27990,66,'Schnottz''s Landing - After completing Battlezone');
