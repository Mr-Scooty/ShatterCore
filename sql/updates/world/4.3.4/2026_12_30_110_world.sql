-- Innkeeper Delaniel. On menu 6620 option 0 is home binding.
-- Hallow's End conditions and the holiday spell belong to option 2.
UPDATE smart_scripts SET event_param2=2, comment='Innkeeper Delaniel - Trick or Treat - Close gossip'
WHERE entryorguid=15433 AND source_type=0 AND id=0 AND event_type=62 AND event_param1=6620;
UPDATE smart_scripts SET comment='Innkeeper Delaniel - Trick or Treat - Cast on the visitor'
WHERE entryorguid=15433 AND source_type=0 AND id=1 AND event_type=61 AND action_type=85 AND action_param1=24751;
