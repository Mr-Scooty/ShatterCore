-- The children leave their house at 07:00 realm time every morning.
UPDATE `game_event` SET `start_time` = '2018-01-01 07:00:00', `description` = 'Children of Goldshire' WHERE `eventEntry` = 76;

-- Keep these scripted absences short. The default five-minute creature respawn
-- otherwise leaves the shared quest giver and interactive targets unavailable.
UPDATE `smart_scripts` SET `action_param2` = 15 WHERE `entryorguid` = 25100 AND `source_type` = 9 AND `id` = 3 AND `action_type` = 41; -- The Escape
UPDATE `smart_scripts` SET `action_param2` = 30 WHERE `entryorguid` = 50047 AND `source_type` = 0 AND `id` = 6 AND `action_type` = 41; -- Fear No Evil
UPDATE `smart_scripts` SET `action_param2` = 30 WHERE `entryorguid` = 42940 AND `source_type` = 0 AND `id` = 3 AND `action_type` = 41; -- Extinguishing Hope

-- The bandit speaks to its target, including when a guard engages it on patrol.
UPDATE `smart_scripts` SET `action_param3` = 1 WHERE `entryorguid` IN (94, 116, 6927) AND `source_type` = 0 AND `event_type` = 4 AND `action_type` = 1 AND `target_type` = 7;

-- Walk back when Stinker's fear ends. Evading whenever 62002 is absent continually resets idle cats.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (7381, 7382, 7384, 7385) AND `source_type` = 0 AND `event_type` = 23 AND `event_param1` = 62002 AND `event_param2` = 0 AND `action_type` = 24;
DELETE FROM `spell_script_names` WHERE `spell_id` = 62000 AND `ScriptName` = 'spell_elwynn_stinker_periodic';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (62000, 'spell_elwynn_stinker_periodic');
