-- Baradin Hold, Dragon Soul season. The server stores Valor in hundredths.
-- Argaloth already awards 35/45. Match that for Occu'thar, and award 100
-- for Alizabal in either size. Keep any unrelated on-kill rewards.
INSERT INTO `creature_onkill_reward` (`creature_id`,`CurrencyId1`,`CurrencyCount1`) VALUES
(52363,396,3500),
(54229,396,4500),
(55869,396,10000),
(57270,396,10000)
ON DUPLICATE KEY UPDATE `CurrencyId1`=396, `CurrencyCount1`=CASE `creature_id` WHEN 52363 THEN 3500 WHEN 54229 THEN 4500 ELSE 10000 END;
