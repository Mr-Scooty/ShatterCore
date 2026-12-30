-- Both modes summon Naz'jar's gauntlet and Waterspout reinforcements at the windows.
DELETE ca FROM creature_addon ca JOIN creature c ON ca.guid=c.guid WHERE c.map=643 AND c.spawnMask=2 AND
    ((c.id=41139 AND c.guid IN (255013,255015)) OR (c.id=44404 AND c.guid IN (255058,255059,255062,255063)));
DELETE FROM creature WHERE map=643 AND spawnMask=2 AND
    ((id=41139 AND guid IN (255013,255015)) OR (id=44404 AND guid IN (255058,255059,255062,255063)));

-- Share the normal timers. Spells resolve to their difficulty variants on cast.
UPDATE smart_scripts SET event_flags=6 WHERE source_type=0 AND event_flags=2 AND
    ((entryorguid=39616 AND id=2) OR (entryorguid IN (40584,40634,40935,40943) AND id IN (0,1)) OR (entryorguid=41139 AND id IN (0,1,2)));
