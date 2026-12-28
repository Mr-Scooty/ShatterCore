-- Salhet's Gambit at the Neferset City Outskirts
DELETE FROM `creature` WHERE `guid`=9100019 AND `id`=49345;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(9100019,49345,1,5034,5679,169,1,-10734,-837,91.76,3.09,60);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=49345;

-- Only the rangers waiting at the base of Mount Akher are permanent.
-- Spawn the scouts in three ambushes at their original coordinates.
DELETE FROM `creature` WHERE `id`=49281 AND `map`=1 AND `guid` BETWEEN 266049 AND 266067;
UPDATE `creature` SET `equipment_id`=1 WHERE `id` IN (49242,49244) AND `guid` BETWEEN 266044 AND 266048;
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=49244;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=49244 AND `spell_id`=91877;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (49244,91877,1,0);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=18 AND `SourceGroup`=49244 AND `SourceEntry`=91877)
    OR (`SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (91877,91934) AND `SourceGroup`=3);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(18,49244,91877,9,28486,0,'Ranger Captain - Salhet''s Gambit'),
(13,3,91877,31,3,49244,'Summon Ranger Captain - at the foot of Mount Akher'),
(13,3,91934,31,3,49281,'Neferset Ambush Threat - Neferset Scout');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=49253 AND `id` IN (0,1)) OR (`entryorguid`=49255 AND `id`=1));
UPDATE `creature_template` SET `AIName`='',`ScriptName`='npc_uldum_ranger_captain' WHERE `entry`=49253;
DELETE FROM `creature_text` WHERE `CreatureID`=49253 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 49253,0,0,`Text`,14,100,`ID`,'Ramkahen Ranger Captain - Salhet''s Gambit' FROM `broadcast_text` WHERE `ID`=49367;
