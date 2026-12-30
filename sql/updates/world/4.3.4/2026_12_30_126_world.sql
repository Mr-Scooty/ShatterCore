-- Both difficulties now sample Karsh's actual position in the stream.
DELETE FROM spell_script_names WHERE spell_id = 75854 AND ScriptName = 'spell_karsh_quicksilver_armor';

-- The centre stalker marks the stream. Only the surrounding grate erupts.
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 13 AND SourceGroup = 1
AND SourceEntry IN (88538,93499) AND ((ConditionTypeOrReference = 31 AND ConditionValue3 = 361683)
    OR (SourceEntry = 93499 AND ConditionTypeOrReference = 35 AND ConditionValue1 = 1));
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment) VALUES
(13,1,88538,31,3,39842,361683,1,'Karsh - Exclude the central stream from Lava Spout'),
(13,1,93499,31,3,39842,361683,1,'Karsh - Exclude the central stream from Bound Flames'),
-- Bound Flames has a map-wide search radius and can otherwise pick the stalker in Corla's room.
(13,1,93499,35,1,100,4,0,'Karsh - Keep Bound Flames in the Lava Spout area');
