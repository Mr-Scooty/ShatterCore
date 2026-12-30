-- Match the heroic entrance minimum in LFGDungeons.dbc (326 and 327).
-- The item level check stays with the Dungeon Finder.
INSERT INTO access_requirement (mapId,difficulty,level_min,comment) VALUES
(33,1,85,'Shadowfang Keep (Heroic entrance)'),
(36,1,85,'The Deadmines (Heroic entrance)')
ON DUPLICATE KEY UPDATE level_min = 85;
