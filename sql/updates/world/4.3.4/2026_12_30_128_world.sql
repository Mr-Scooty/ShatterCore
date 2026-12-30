-- RewardOnKill uses the difficulty template. The heroic award was on normal Obsidius.
DELETE FROM creature_onkill_reward
WHERE creature_id = 39705 AND RewOnKillRepFaction1 = 1162 AND CurrencyId1 = 395 AND CurrencyCount1 = 7000;
INSERT INTO creature_onkill_reward (creature_id,RewOnKillRepFaction1,MaxStanding1,RewOnKillRepValue1,CurrencyId1,CurrencyCount1)
VALUES (39706,1162,7,250,395,7000)
ON DUPLICATE KEY UPDATE RewOnKillRepFaction1 = 1162, MaxStanding1 = 7, RewOnKillRepValue1 = 250, CurrencyId1 = 395, CurrencyCount1 = 7000;
