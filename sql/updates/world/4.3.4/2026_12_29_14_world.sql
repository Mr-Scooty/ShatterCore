-- Ignition. The stationary eyes are attachments 0/1 on the guardian.
DELETE FROM `creature` WHERE `guid` IN (265862,265863) AND `id`=47037;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=47032;
UPDATE `creature_template` SET `DamageModifier`=9.5,`AIName`='',`ScriptName`='npc_uldum_titanic_guardian' WHERE `entry`=47032;
UPDATE `creature_template` SET `AIName`='PassiveAI',`unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (47037,47047,47065);
UPDATE `creature_template` SET `speed_run`=0.45 WHERE `entry`=47047;
UPDATE `creature_template` SET `ScriptName`='npc_uldum_solar_meteor' WHERE `entry`=47058;
DELETE FROM `creature_text` WHERE `CreatureID`=47032 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextId`,`comment`)
SELECT 47032,0,0,`Text`,41,100,`ID`,'Titanic Guardian - Meteor lands' FROM `broadcast_text` WHERE `ID`=47162;

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_activate_guardian';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (87623,'spell_uldum_activate_guardian');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (87623,87663,87665,87747,87751);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`Comment`) VALUES
(13,1,87623,31,3,47032,'Activate Guardian - Titanic Guardian'),
(13,1,87663,31,3,47047,'Burning Gaze - Beam target'),
(13,1,87665,31,3,47047,'Burning Gaze - Beam target'),
(13,2,87747,31,3,47032,'Launch Meteor - Titanic Guardian'),
(13,3,87751,31,3,47032,'Backlash - Titanic Guardian');

-- Bring the question mark above the floor of the raised platform.
UPDATE `creature` SET `position_z`=285.12 WHERE `guid`=265882 AND `id`=50401;
UPDATE `creature_template` SET `VehicleId`=1176,`flags_extra`=`flags_extra`|128,`ScriptName`='npc_uldum_ignition_camera' WHERE `entry`=50392;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_uldum_ignition';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (93939,'spell_uldum_ignition');

-- The lens and underground beams only appear once the lens is installed.
DELETE FROM `gameobject_addon` WHERE `guid`=206255;
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (206255,18,100);
UPDATE `gameobject_addon` SET `invisibilityType`=18,`invisibilityValue`=100 WHERE `guid` IN (206253,206254);
DELETE FROM `spell_area` WHERE `spell`=87820 AND `area`=5601;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES (87820,5601,27903,64,3);

-- The two outdoor beams have extended visibility. Hide them until their
-- respective obelisks have been powered, including for nearby spectators.
DELETE FROM `gameobject_addon` WHERE `guid` IN (206003,206265);
INSERT INTO `gameobject_addon` (`guid`,`invisibilityType`,`invisibilityValue`) VALUES (206003,18,100),(206265,18,100);
DELETE FROM `spell_area` WHERE `spell`=84481 AND `area` IN (5423,5597);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_start_status`,`flags`) VALUES
(84481,5423,27669,66,3),
(84481,5597,27903,64,3);
