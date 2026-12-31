-- The original template suppresses lethal damage. This encounter completes
-- through JustDied, with the Minor Cache providing the loot.
-- Vehicle 584 has no seats in build 15595. 1811 carries the blade on the
-- chest attachment and the six cosmetic strike points in seats 1-6.
UPDATE creature_template SET StaticFlags=StaticFlags & ~8, VehicleId=1811 WHERE entry=54969;

-- The blade reacts to incoming attacks. Use the proc chance on 109542
-- and prevent the triggered Magistrike damage from feeding back into it.
DELETE FROM spell_proc WHERE SpellId=104820;
INSERT INTO spell_proc (SpellId,SpellTypeMask,SpellPhaseMask,Chance,Cooldown) VALUES (104820,1,0,20,1500);
-- Alert only exposed players near the guardian. The periodic damage uses
-- a second 200-yard area selection in the client spell data.
UPDATE creature_template SET ScriptName='npc_woe_guardian_demon' WHERE entry=54927;
DELETE FROM spell_script_names WHERE spell_id=102561 AND ScriptName='spell_woe_demon_grip';
INSERT INTO spell_script_names VALUES (102561,'spell_woe_demon_grip');
DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN (105720,103992);
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment) VALUES
(13,1,105720,31,4,0,'Demon Grip - players'),
(13,1,105720,1,102561,2,'Demon Grip - only victims held by a guardian'),
(13,1,103992,31,4,0,'Abyssal Flames - players');

-- Illidan calls the Abyssal into combat after he uses the Waters.
UPDATE creature_template SET AIName='SmartAI',unit_flags=unit_flags | 768 WHERE entry=55510;
DELETE FROM smart_scripts WHERE entryorguid=55510 AND source_type=0 AND id=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,action_param2,target_type,comment)
VALUES (55510,0,0,0,100,2500,3500,3000,4000,11,103992,2,1,'Abyssal Doombringer - In combat - Abyssal Flames');

-- Reset long-lived heroic spawns even if the dead actor has been unloaded.
DELETE FROM spawn_group WHERE groupId IN (476,477);
DELETE FROM spawn_group_template WHERE groupId IN (476,477);
INSERT INTO spawn_group_template (groupId,groupName,groupFlags) VALUES
(476,'Well of Eternity - Enchanted Magi',0),
(477,'Well of Eternity - Captain Varo''then',0);
INSERT INTO spawn_group (groupId,spawnType,spawnId)
SELECT IF(id=55419,477,476),0,guid FROM creature WHERE map=939 AND id IN (54882,54883,54884,55419);
