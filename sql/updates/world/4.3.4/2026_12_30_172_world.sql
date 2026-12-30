-- Heroic Deadmines. The miners and envokers could roll level 84 and
-- the two Mine Bunnies as low as 80. At level 85 their existing health
-- modifiers give 116235, 929880 and 619920 HP respectively.
UPDATE `creature_template` SET `minlevel` = 85
WHERE `entry` IN (48811,48812,48820,48821) AND `maxlevel` = 85 AND `minlevel` < 85;
