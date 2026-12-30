-- Beyond the Graves and Recruitment share Darnell's six-seat vehicle.
DELETE FROM spell_area WHERE spell=91938 AND quest_start IN (25089,26800);
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,gender,flags,quest_start_status,quest_end_status) VALUES
(91938,85,25089,0,0,0,2,3,10,0),
(91938,85,26800,0,0,0,2,3,10,0);
UPDATE creature_template SET ScriptName='npc_deathknell_darnell' WHERE entry=49337;
UPDATE conditions SET ConditionTypeOrReference=47, ConditionValue2=10, NegativeCondition=0
WHERE SourceTypeOrReferenceId=22 AND SourceEntry=49337 AND SourceGroup=1 AND ConditionValue1=25089;
-- Avoid Saltain removing another player's escort or nearby world spawns.
DELETE FROM smart_scripts WHERE (source_type=0 AND entryorguid=1740 AND id IN (0,1,2))
 OR (source_type=9 AND entryorguid IN (174000,174001));
UPDATE creature_template SET AIName='' WHERE entry=1740 AND AIName='SmartAI';

-- Picking up a Scarlet Corpse requires the player's explicit selection.
DELETE FROM creature_queststarter WHERE id=49340 AND quest=26800;
UPDATE creature_template SET AIName='',ScriptName='npc_deathknell_scarlet_corpse',npcflag=(npcflag & ~2) | 16777216 WHERE entry=49340;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=49340;
DELETE FROM npc_spellclick_spells WHERE npc_entry=49340 AND spell_id=91942;
INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES (49340,91942,1,0);
DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=49340 AND SourceEntry=91942;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment)
VALUES (18,49340,91942,9,26800,'Scarlet Corpse - Recruitment in progress');
