-- Westfall and the handoff to Redridge. Captain Sanders' treasure map is open to both factions.
UPDATE quest_template_addon SET AllowableRaces = 2098253
WHERE ID IN (26209,26213,26214,26215,26228,26229,26230,26232,26236,26237,26241,26252,26257,26266,26270,26271,
             26286,26287,26288,26289,26290,26291,26292,26295,26296,26297,26319,26320,26322,26371,26761)
AND AllowableRaces = 8388607;

-- The board and NPC introductions are alternatives. Neither is required to start the investigation.
UPDATE quest_template_addon SET ExclusiveGroup = 26378 WHERE ID IN (26378,28562);
UPDATE quest_template_addon SET ExclusiveGroup = 26365 WHERE ID IN (26365,28563);

-- Both jobs at the Saldean farm must be turned in. Westfall Stew is already the previous quest.
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 19 AND SourceGroup = 0 AND SourceEntry = 26270
AND ConditionTypeOrReference = 8 AND ConditionValue1 = 26237;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceEntry,ConditionTypeOrReference,ConditionValue1,Comment)
VALUES (19,26270,8,26237,'You Have Our Thanks - require Times are Tough');
