-- Rotten to the Core also requires an active High Priestess Azil encounter.
-- The client criterion supplies the 60 kills, difficulty and ten-second timer.
DELETE FROM achievement_criteria_data WHERE criteria_id=16010 AND type=18;
INSERT INTO achievement_criteria_data (criteria_id,type,value1,value2,ScriptName) VALUES (16010,18,0,0,'');
