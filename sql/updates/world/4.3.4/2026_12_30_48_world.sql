-- Ensure the capital reception is applied on arrival, including after an intercontinental portal.
-- The normal Chapter V aura removal can happen while the player is outside both maps.
DELETE FROM spell_area WHERE (spell,area,quest_start) IN ((58530,1519,13188),(58551,1637,13189));
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,gender,flags,quest_start_status,quest_end_status) VALUES
(58530,1519,13188,13188,0,2098253,2,3,10,11),
(58551,1637,13189,13189,0,946,2,3,10,11);

-- The vanquisher is a player-flown vehicle, like the Eye of Acherus.
INSERT INTO creature_template_movement (CreatureId,Flight) VALUES (28670,2) ON DUPLICATE KEY UPDATE Flight=2;
