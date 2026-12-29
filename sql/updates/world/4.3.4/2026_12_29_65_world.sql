-- The Exodar already has a working Wondervolt trap (41686) alongside
-- machine 41186. Remove the overlapping trigger from the new decorations.
DELETE g, e FROM gameobject g
JOIN game_event_gameobject e ON e.guid=g.guid AND e.eventEntry=2
JOIN gameobject original ON original.guid=41686 AND original.id=g.id AND original.map=g.map
JOIN game_event_gameobject activeTrap ON activeTrap.guid=original.guid AND activeTrap.eventEntry=e.eventEntry
WHERE g.guid=9103849 AND g.id=180797 AND g.map=530;
