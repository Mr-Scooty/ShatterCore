-- Erunak uses invisibility type 5 in both wrecks. The two detection
-- spells have different area restrictions in build 15595. Restore the
-- correct one on entry, including a relog or a return to the wreck.
-- Quest state mask 66 covers complete and rewarded Call of Duty.
DELETE FROM spell_area WHERE (spell=75974 AND quest_start=14482 AND area IN (5012,5051,5052))
    OR (spell=77790 AND quest_start=25924 AND area IN (5056,5051,5052));
INSERT INTO spell_area (spell,area,quest_start,quest_start_status,flags) VALUES
(75974,5012,14482,66,3), -- The Briny Cutter
(77790,5056,25924,66,3), -- The Immortal Coil
(75974,5051,14482,66,0), -- Preserve the adjacent spell areas
(75974,5052,14482,66,0),
(77790,5051,25924,66,0),
(77790,5052,25924,66,0);
