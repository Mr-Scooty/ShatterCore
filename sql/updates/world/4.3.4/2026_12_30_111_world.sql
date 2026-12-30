-- Unexpected Results. When all three attackers die the counter event has
-- no invoker. Resolve the party from the player saved at quest acceptance.
UPDATE smart_scripts SET action_type=26, comment='Apprentice Mirveda - Ambush defeated - Credit the nearby party'
WHERE entryorguid=15402 AND source_type=0 AND id=5 AND event_type=77 AND action_param1=8488 AND target_type=12 AND target_param1=1;

-- Mirveda helps defend herself with Fireball throughout the attack.
UPDATE smart_scripts SET event_param1=900, event_param2=900, event_param3=3000, event_param4=4000
WHERE entryorguid=15402 AND source_type=0 AND id=3 AND event_type=0 AND action_type=11 AND action_param1=20811;
