-- Throne of the Tides, normal. Use the 4.3.4 journal entries for Ghur'sha (103) and Ozumat (104).
-- The previous cache reference belongs to Siamat and is still used in the Lost City.
DELETE FROM creature_loot_template WHERE Entry=40788 AND Item IN (55229,55235,55236,55237,55248,56276,56277,56278,56280);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(40788,55229,0,1,1,1),
(40788,55235,0,1,1,1),
(40788,55236,0,1,1,1),
(40788,55237,0,1,1,1),
(40788,55248,0,1,1,1);

DELETE FROM reference_loot_template WHERE Entry=297110;
INSERT INTO reference_loot_template (Entry,Item,Chance,GroupId,MinCount,MaxCount) VALUES
(297110,55249,0,1,1,1),
(297110,55250,0,1,1,1),
(297110,55251,0,1,1,1),
(297110,55252,0,1,1,1),
(297110,55253,0,1,1,1),
(297110,55254,0,1,1,1),
(297110,55255,0,1,1,1),
(297110,55256,0,1,1,1),
(297110,55258,0,1,1,1),
(297110,55259,0,1,1,1);

UPDATE gameobject_loot_template SET Reference=297110 WHERE Entry=29711 AND Reference=448190;
