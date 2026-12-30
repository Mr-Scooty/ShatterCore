-- The three missing introductions lead into the Cataclysm practice quests.
DELETE FROM creature_queststarter WHERE (id=16501 AND quest=9287) OR (id=16499 AND quest=9288) OR (id=16503 AND quest=9289);
INSERT INTO creature_queststarter (id,quest) VALUES (16501,9287),(16499,9288),(16503,9289);
DELETE FROM creature_questender WHERE (id=16501 AND quest=9287) OR (id=16499 AND quest=9288) OR (id=16503 AND quest=9289);
INSERT INTO creature_questender (id,quest) VALUES (16501,9287),(16499,9288),(16503,9289);

-- The old immunity to players also blocks friendly casts of Flash Heal.
UPDATE creature_template SET unit_flags=unit_flags & ~256 WHERE entry=16971;
