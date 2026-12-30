-- After a summon appears, SmartAI resets its last invoker before the
-- delayed actions run. Keep each ancestor's dialogue and spells attached
-- to the player who summoned that ancestor, even with other players nearby.
UPDATE smart_scripts SET target_type=23
WHERE source_type=9 AND entryorguid IN (1737900,1739100,1739200,1741000) AND target_type=7;

-- Yor used to save everyone inside 30 yards at spawn time.
UPDATE smart_scripts SET link=0 WHERE source_type=0 AND entryorguid=17393 AND id=0 AND action_param1=1739300;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17393 AND id=1 AND action_type=64;
UPDATE smart_scripts SET target_type=23,target_param1=0
WHERE source_type=9 AND entryorguid IN (1739300,1739301) AND target_type=12 AND target_param1=1;
