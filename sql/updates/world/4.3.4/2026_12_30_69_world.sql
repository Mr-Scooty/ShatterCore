-- The Wakening. The three speakers are personal summons. Recreate them on
-- entry or login while the quest is in progress, including inside the crypt.
DELETE FROM spell_area WHERE spell IN (91873,91874,91876) AND quest_start=24960;
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,gender,flags,quest_start_status,quest_end_status) VALUES
(91873,85,24960,0,0,16,2,3,8,0),
(91874,85,24960,0,0,16,2,3,8,0),
(91876,85,24960,0,0,16,2,3,8,0);
DELETE FROM smart_scripts WHERE source_type=9 AND entryorguid=230700;
-- The speakers are gossip targets. Only Caice offers the quest.
DELETE FROM creature_queststarter WHERE quest=24960 AND id IN (38895,49230,49231);
UPDATE creature_template SET npcflag=npcflag & ~2 WHERE entry IN (38895,49230,49231);
