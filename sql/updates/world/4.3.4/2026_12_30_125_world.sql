-- Heroic encounter loot from build 15595 JournalEncounterItem.
-- Erunak survives the encounter. The detached Mindbender carries the loot.
UPDATE creature_template SET lootid = 49082 WHERE entry = 49082;
DELETE FROM creature_loot_template
WHERE (Entry = 49082 AND Item IN (56276,56277,56278,56279,56280))
   OR (Entry = 48943 AND Item = 65168);
INSERT INTO creature_loot_template (Entry,Item,Chance,GroupId,Comment) VALUES
(49082,56276,0,1,'Mindbender Ghur''sha (Heroic)'),
(49082,56277,0,1,'Mindbender Ghur''sha (Heroic)'),
(49082,56278,0,1,'Mindbender Ghur''sha (Heroic)'),
(49082,56279,0,1,'Mindbender Ghur''sha (Heroic)'),
(49082,56280,0,1,'Mindbender Ghur''sha (Heroic)'),
(48943,65168,0,1,'Admiral Ripsnarl (Heroic)');

DELETE FROM reference_loot_template WHERE Entry = 43415 AND Item = 56372;
INSERT INTO reference_loot_template (Entry,Item,Chance,GroupId,Comment) VALUES
(43415,56372,0,1,'Asaad (Heroic)');
