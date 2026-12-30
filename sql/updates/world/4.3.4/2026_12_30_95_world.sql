-- Bandits! The thirty recorded locations are alternatives for one hidden
-- bandit. Preserve the existing terrain positions, wander radii and loot.
DELETE FROM pool_members WHERE poolSpawnId=352401 AND type=0 AND spawnId BETWEEN 84104 AND 84133;
DELETE FROM pool_template WHERE entry=352401;
INSERT INTO pool_template (entry,max_limit,description) VALUES (352401,1,'Azuremyst Isle - Blood Elf Bandit');
INSERT INTO pool_members (type,spawnId,poolSpawnId,chance,description)
SELECT 0,guid,352401,0,'Azuremyst Isle - Blood Elf Bandit' FROM creature
WHERE map=530 AND id=17591 AND guid BETWEEN 84104 AND 84133;
UPDATE creature SET spawntimesecs=35 WHERE map=530 AND id=17591 AND guid BETWEEN 84104 AND 84133;

-- The saboteurs keep their burning torches and use Thorns in combat.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=17278;
DELETE FROM smart_scripts WHERE source_type=0 AND entryorguid=17278 AND id=0;
INSERT INTO smart_scripts (entryorguid,source_type,id,event_type,event_chance,event_flags,action_type,action_param1,target_type,comment) VALUES
(17278,0,0,4,100,1,11,31271,1,'Venture Co. Saboteur - On aggro - Cast Thorns');
