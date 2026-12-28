-- The third-floor wardens in Doing It The Hard Way. Isiset and her aspects.
UPDATE `creature_template` SET `ScriptName`='boss_isiset' WHERE `entry`=39587;
UPDATE `creature_template` SET `ScriptName`='npc_isiset_mirror_image' WHERE `entry` IN (39720,39721,39722);
UPDATE `creature_template` SET `ScriptName`='npc_celestial_familiar' WHERE `entry`=39795;
UPDATE `creature_template` SET `ScriptName`='npc_isiset_spatial_flux' WHERE `entry`=48707;
UPDATE `creature_template` SET `ScriptName`='npc_isiset_energy_flux' WHERE `entry`=48709;

DELETE FROM `creature_text` WHERE `CreatureID`=39587 AND `GroupID` BETWEEN 0 AND 4;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`Sound`,`BroadcastTextId`,`comment`)
SELECT 39587,speech.grp,speech.line,bt.`Text1`,IF(speech.grp=2,41,14),100,bt.`SoundEntriesID`,bt.`ID`,'Isiset'
FROM `broadcast_text` bt JOIN (
    SELECT 44772 AS id,0 AS grp,0 AS line UNION ALL
    SELECT 44777,1,0 UNION ALL
    SELECT 40960,2,0 UNION ALL
    SELECT 44773,3,0 UNION ALL
    SELECT 44774,3,1 UNION ALL
    SELECT 44775,4,0 UNION ALL
    SELECT 44776,4,1
) speech ON speech.id=bt.`ID`;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_isiset_veil_of_sky','spell_isiset_supernova_filter','spell_isiset_call_of_sky','spell_isiset_random_player');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(74133,'spell_isiset_veil_of_sky'),
(74372,'spell_isiset_veil_of_sky'),
(74373,'spell_isiset_veil_of_sky'),
(90760,'spell_isiset_veil_of_sky'),
(90761,'spell_isiset_veil_of_sky'),
(90762,'spell_isiset_veil_of_sky'),
(74137,'spell_isiset_supernova_filter'),
(76670,'spell_isiset_supernova_filter'),
(90758,'spell_isiset_supernova_filter'),
(90755,'spell_isiset_call_of_sky'),
(74374,'spell_isiset_random_player'),
(89886,'spell_isiset_random_player'),
(90735,'spell_isiset_random_player');

-- The heroic beam originates at the portal and follows the summoned focus.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (90741,74043);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,90741,31,3,48707,'Energy Flux Spawn Trigger targets Spatial Flux'),
(13,1,74043,31,3,48709,'Energy Flux Visual targets Energy Flux');
