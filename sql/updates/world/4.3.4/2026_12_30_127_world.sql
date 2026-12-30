-- The same abilities have heroic variants in SpellDifficulty.dbc.
UPDATE smart_scripts SET event_flags = event_flags | 4
WHERE source_type = 0 AND (event_flags & 2) <> 0 AND (
    (entryorguid = 39994 AND id BETWEEN 1 AND 5) OR
    (entryorguid = 40017 AND id BETWEEN 1 AND 3) OR
    (entryorguid IN (40019,40023) AND id IN (0,1)) OR
    (entryorguid = 40084 AND id = 0));

DELETE FROM spell_script_names WHERE (spell_id,ScriptName) IN
((93662,'spell_brc_heart_seeker_blade'),(93674,'spell_brc_shadow_prison'));
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(93662,'spell_brc_heart_seeker_blade'),
(93674,'spell_brc_shadow_prison');

-- Share the impact damage among Meteor's targets.
INSERT INTO spell_custom_attr (entry,attributes) VALUES (93668,8)
ON DUPLICATE KEY UPDATE attributes = attributes | 8;

-- Finkle offers the same quest chain on heroic. Group 452 gates this copy on Obsidius.
UPDATE creature SET spawnMask = spawnMask | 2 WHERE guid = 396569 AND id = 49476 AND map = 645;
