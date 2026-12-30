-- Throne of the Tides. Heroic Ozumat uses the level 86 base health
-- (80,195 x 325), like Neptulon. The other heroic bosses are level 87.
UPDATE `creature_template` SET `minlevel` = 86, `maxlevel` = 86
WHERE `entry` = 49097 AND `minlevel` = 87 AND `maxlevel` = 87;
