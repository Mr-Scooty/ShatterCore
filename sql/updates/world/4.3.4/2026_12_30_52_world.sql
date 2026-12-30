-- The Scarlet Enclave has separate Alliance and Horde world maps. The built-in map
-- script initializes world states 4485 and 4486 for conditions on each copy.
INSERT INTO world_map_template (mapID,ScriptName) VALUES (609,'world_map_set_faction_worldstates_609')
ON DUPLICATE KEY UPDATE ScriptName=IF(COALESCE(ScriptName,'')='','world_map_set_faction_worldstates_609',ScriptName);
