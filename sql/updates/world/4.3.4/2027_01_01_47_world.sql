-- Dragon Soul Raid Finder health. Only the dedicated 25-player LFR stat
-- templates are affected. Deathwing starts the last phase at 20% (57M).
-- Source: the 4.3 Icy Veins LFR health tables, before Power of the Aspects.
UPDATE `creature_template` c
JOIN `creature_classlevelstats` s ON s.`class`=c.`unit_class` AND s.`level`=c.`minlevel`
SET c.`HealthModifier`=(CASE c.`entry`
    WHEN 58243 THEN 872000
    WHEN 58244 THEN 2600000
    WHEN 58245 THEN 111000000
    WHEN 58246 THEN 39000000
    WHEN 58247 THEN 35000000
    WHEN 58248 THEN 2400000
    WHEN 58249 THEN 7500000
    WHEN 58253 THEN 1200000
    WHEN 58254 THEN 19000000
    WHEN 58255 THEN 440000
    WHEN 58256 THEN 7000000
    WHEN 58257 THEN 285000000
    WHEN 58258 THEN 63000000
    WHEN 58259 THEN 25000000
    WHEN 58260 THEN 1500000
    WHEN 58261 THEN 373000
    WHEN 58262 THEN 1500000
    WHEN 58263 THEN 871000
    WHEN 58264 THEN 6500000
END) / s.`basehp3`
WHERE c.`entry` IN (58243,58244,58245,58246,58247,58248,58249,58253,58254,58255,58256,58257,58258,58259,58260,58261,58262,58263,58264) AND c.`exp`=3 AND s.`basehp3`>0;
