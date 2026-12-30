-- By the Skin of His Teeth. Use the same roof and landing AI for the scripted
-- pack and the two summons from spells 66836 and 66925.
UPDATE creature_template SET AIName='', ScriptName='npc_gilneas_prison_worgen', flags_extra=flags_extra | 64
WHERE entry IN (35167,35170,35188,35456,35457);
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid IN (35167,35456);

DELETE FROM spell_script_names WHERE spell_id=66853 AND ScriptName IN
    ('spell_gen_gilneas_prison_periodic_dummy','spell_gilneas_prison_periodic_dummy');
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (66853,'spell_gilneas_prison_periodic_dummy');

-- Crowley starts the waves and the two-minute timer. Only retain them while
-- the quest is incomplete, so an abandoned attempt cannot credit a later one.
DELETE FROM spell_area WHERE spell IN (66894,68218) AND area=0 AND quest_start=14154;
INSERT INTO spell_area (spell,area,quest_start,gender,flags,quest_start_status) VALUES
(66894,0,14154,2,2,8),(68218,0,14154,2,2,8);
