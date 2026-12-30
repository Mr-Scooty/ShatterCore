-- GS-9x follows the player and cleans one of the sixteen geysers at a time.
UPDATE `creature_template` SET `ScriptName`='npc_gs_9x_multi_bot' WHERE `entry`=42598;
UPDATE `creature_template` SET `ScriptName`='npc_dun_morogh_toxic_pool' WHERE `entry`=42563;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=79424;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`Comment`) VALUES
(13,1,79424,0,31,0,3,42563,0,'Clean Up Toxic Pool targets a Toxic Pool');

-- The cage already summons a prisoner. Spell 79606 needs an explicit target and
-- cannot be self-cast by the opener. Credit the invoker on activation instead.
UPDATE `smart_scripts` SET `action_type`=33, `action_param1`=42645, `comment`='Makeshift Cage - Open - Credit the rescuer'
WHERE `entryorguid`=204019 AND `source_type`=1 AND `id`=1;
UPDATE `smart_scripts` SET `event_param1`=15000, `event_param2`=15000 WHERE `entryorguid`=20401900 AND `source_type`=9 AND `id`=0;
UPDATE `creature_template` SET `AIName`='SmartAI', `npcflag`=`npcflag` & ~2 WHERE `entry`=42645;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI', `Data1`=26318 WHERE `entry`=204042;
DELETE FROM `smart_scripts` WHERE (`entryorguid`=42645 AND `source_type`=0) OR (`entryorguid`=204042 AND `source_type`=1);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(42645,0,0,1,38,1,1,1,0,0,1,0,0,'Captured Demolitionist - Released - Thank rescuer'),
(42645,0,1,2,61,0,0,114,0,0,1,0,0,'Captured Demolitionist - Released - Run out of cage'),
(42645,0,2,0,61,0,0,41,4000,0,1,0,0,'Captured Demolitionist - Released - Despawn'),
(204042,1,0,0,70,2,0,45,1,1,19,42739,25,'Detonator - Activated - Trigger Frostmane Hold explosion');
UPDATE `smart_scripts` SET `target_y`=10 WHERE `entryorguid`=42645 AND `source_type`=0 AND `id`=1;

-- The recap grants its credit at the end. Retain the opening delay before the briefing.
UPDATE `smart_scripts` SET `action_type`=59, `action_param1`=0, `comment`='High Tinker Mekkatorque - Briefing - Walk to the holo-table'
WHERE `source_type`=9 AND `entryorguid`=4231700 AND `id`=2;
