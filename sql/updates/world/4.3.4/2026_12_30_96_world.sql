-- The quest objectives themselves should not offer these quests. Leave
-- Zalduun and Vindicator Aldar as the respective starters and enders.
DELETE FROM creature_queststarter WHERE (id=16483 AND quest=9283) OR (id=16534 AND quest=9303);
UPDATE creature_template SET npcflag=npcflag & ~2 WHERE entry IN (16483,16534);

-- Path of Defense taught three pre-Cataclysm warrior skills. Ruada's
-- challenge and Behomat's choice of weapons remain available in 4.3.4.
UPDATE quest_template SET RewardSpell=0 WHERE ID IN (9582,10350) AND RewardSpell=8121;

-- Use Odesyus's create-item spell with its corrected target.
UPDATE smart_scripts SET action_type=11,action_param1=30353,action_param2=2
WHERE entryorguid=17240 AND source_type=0 AND id=5 AND event_type=62 AND event_param1=7399;

-- Have the youngling address the attacker when combat starts.
UPDATE smart_scripts SET action_param3=1,target_type=7,target_param1=0
WHERE entryorguid=17587 AND source_type=0 AND id=15 AND action_type=1;
