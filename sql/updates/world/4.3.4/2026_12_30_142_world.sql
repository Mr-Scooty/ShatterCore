-- Use each vehicle's own summoner, even when two Pygmy stacks overlap.
DELETE FROM smart_scripts WHERE source_type=0 AND
 ((entryorguid=44897 AND id=2) OR (entryorguid=44898 AND id IN (0,1)));
UPDATE smart_scripts SET event_flags=event_flags & ~2 WHERE source_type=0 AND
 ((entryorguid=44896 AND id IN (1,2)) OR (entryorguid=44897 AND id=4)
 OR (entryorguid=44898 AND id IN (4,5)) OR (entryorguid IN (44926,44932) AND id=2));

-- Vicious Leeches, Venomfang Crocolisks and Tamed Tol'vir Prowlers.
-- Keep the heroic health modifiers from the client templates.
UPDATE creature_template SET difficulty_entry_1=CASE entry
 WHEN 44234 THEN 49312 WHEN 44260 THEN 49313 WHEN 45096 THEN 49332 END
WHERE entry IN (44234,44260,45096);
UPDATE creature_template h JOIN creature_template n ON n.difficulty_entry_1=h.entry
SET h.minlevel=85,h.maxlevel=85,h.exp=3,h.faction=n.faction,h.unit_flags=n.unit_flags,
 h.DamageModifier=CASE h.entry WHEN 49313 THEN 15 ELSE 8 END
WHERE h.entry IN (49312,49313,49332);
-- Match other Oathsworn and Neferset melee attacks of the same rank.
UPDATE creature_template SET DamageModifier=CASE entry WHEN 49333 THEN 55 ELSE 50 END
WHERE entry IN (49333,49324) AND DamageModifier=1;
UPDATE creature_template_addon SET auras='95184' WHERE entry=49321;
UPDATE creature_template_addon SET auras='84186' WHERE entry=49332;

-- The Darkcaster's Meteor splits the total between players in its radius.
INSERT INTO spell_custom_attr (entry,attributes) VALUES (90023,8)
ON DUPLICATE KEY UPDATE attributes=attributes | 8;
