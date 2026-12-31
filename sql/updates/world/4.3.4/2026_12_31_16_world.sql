-- Give all four possible Echoes the same level 87 heroic kill reward.
-- Jaina and Murozond already grant 70 Justice Points and 250 championing reputation.
INSERT INTO `creature_onkill_reward` (`creature_id`,`RewOnKillRepFaction1`,`MaxStanding1`,`RewOnKillRepValue1`,`CurrencyId1`,`CurrencyCount1`) VALUES
(54123,1162,7,250,395,7000),
(54431,1162,7,250,395,7000),
(54544,1162,7,250,395,7000)
ON DUPLICATE KEY UPDATE `RewOnKillRepFaction1`=1162, `MaxStanding1`=7, `RewOnKillRepValue1`=250, `CurrencyId1`=395, `CurrencyCount1`=7000;
