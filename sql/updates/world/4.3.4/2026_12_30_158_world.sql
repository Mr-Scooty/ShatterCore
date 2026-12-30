-- Shadowfang Keep: keep the faction leaders' original door timings.
-- A replay of the scene after loading a save must not close an open door.
UPDATE `smart_scripts` SET
    `action_type` = 34,
    `action_param1` = CASE `target_param1` WHEN 224824 THEN 12 WHEN 224839 THEN 11 WHEN 224840 THEN 10 END,
    `action_param2` = 3, `action_param3` = 0,
    `target_type` = 1, `target_param1` = 0,
    `comment` = 'Shadowfang Keep - Ivar / Belmont - Open the door through the instance script'
WHERE `source_type` = 9 AND `action_type` = 9 AND `target_type` = 14 AND `target_param1` IN (224824,224839,224840)
  AND (`entryorguid`,`id`) IN ((4700600,14),(4729301,7),(4700601,7),(4729302,11),(4700602,4),(4729303,2));
