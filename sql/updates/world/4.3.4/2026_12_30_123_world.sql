-- Release the vision on map transfer, even when entering the outdoor hideout
-- with the same area ID. The bind sight script only loads for camera 42693.
DELETE FROM spell_script_names WHERE spell_id = 6277 AND ScriptName = 'spell_westfall_vision_bind_sight';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (6277,'spell_westfall_vision_bind_sight');

-- The rally is started by the square's trigger. Only remove the lock on
-- leaving Westfall or ending the quest. Never summon the figure on zone entry.
DELETE FROM spell_area WHERE spell = 79551 AND area = 40 AND quest_start = 26297;
INSERT INTO spell_area (spell,area,quest_start,flags,quest_start_status) VALUES (79551,40,26297,2,8);
