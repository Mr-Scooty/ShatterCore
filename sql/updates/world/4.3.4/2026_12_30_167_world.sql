-- Glory of the Cataclysm Hero. This reward used the standard Postmaster retrieval mail in 4.3.4.
DELETE FROM `achievement_reward` WHERE `ID`=4845;
INSERT INTO `achievement_reward` (`ID`,`ItemID`,`Sender`,`Subject`,`Text`) VALUES
(4845,62900,34337,'Recovered Item','We recovered a lost item in the twisting nether and noted that it was yours.$B$BPlease find said object enclosed.');
