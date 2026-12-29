-- The 15595 calendar gives Winter Veil a single 432-hour stage. The gift
-- window shares its end and starts December 25 at 05:00 realm time.
UPDATE game_event SET end_time='2037-01-03 00:00:00' WHERE eventEntry IN (2,52);
UPDATE game_event SET length=11580 WHERE eventEntry=52;

-- The Cataclysm quest text sends players to Baine in Thunder Bluff.
DELETE FROM creature_questender WHERE id IN (3057,36648) AND quest=7061;
INSERT INTO creature_questender (id,quest) VALUES (36648,7061);

-- The Wondervolt operators direct players to the tree once gifts are available.
DELETE FROM game_event_creature_quest WHERE eventEntry IN (2,52) AND id=15732 AND quest IN (8827,8828);
INSERT INTO game_event_creature_quest (eventEntry,id,quest) VALUES (52,15732,8827),(52,15732,8828);

-- Six parcels per capital. Replace the older food and annual gift quests,
-- and make the 2011 parcel an event quest instead of a permanent offer.
DELETE FROM gameobject_queststarter WHERE (id=187236 AND quest IN (28878,29385)) OR (id=180746 AND quest IN (8767,8788));
DELETE FROM gameobject_questender WHERE (id=187236 AND quest=28878) OR (id=180746 AND quest=8767);
DELETE FROM game_event_gameobject_quest WHERE eventEntry=52 AND ((id=187236 AND quest IN (28878,29385)) OR (id=180746 AND quest=8767));
INSERT INTO game_event_gameobject_quest (eventEntry,id,quest) VALUES (52,187236,29385);
DELETE FROM game_event_seasonal_questrelation WHERE questId IN (29385,8827,8828);
INSERT INTO game_event_seasonal_questrelation (questId,eventEntry) VALUES (29385,52),(8827,52),(8828,52);

DELETE FROM item_loot_template WHERE Entry=70938 AND Item=70923;
INSERT INTO item_loot_template (Entry,Item,Chance,Comment) VALUES
(70938,70923,100,'Winter Veil Gift - Gaudy Winter Veil Sweater (2011)');

-- Greatfather Winter is Here! is a breadcrumb. The milk and cookies
-- turn-in is also available to players who go straight to Greatfather.
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND ConditionTypeOrReference=8
  AND ((SourceEntry=6962 AND ConditionValue1 IN (6961,7021,7024)) OR (SourceEntry=7025 AND ConditionValue1 IN (7022,7023)));
