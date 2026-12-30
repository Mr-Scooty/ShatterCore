-- Apply heroic saves to the bosses' difficulty templates. Augh already has the flag.
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 1 WHERE `entry` IN
(39666,                             -- Blackrock Caverns
 49080,49064,49082,                 -- Throne of the Tides
 48902,48710,48776,                 -- Halls of Origination
 48932,49043,48951,51088,           -- Lost City of the Tol'vir
 49541,                             -- Vanessa VanCleef
 49708,49709,49710,49711,49712);    -- Shadowfang Keep

-- Never save a party for killing trash or a summoned encounter helper.
UPDATE `creature_template` SET `flags_extra` = `flags_extra` & ~1 WHERE `entry` IN
(40085,                                              -- Bellows Slave
 45504,45981,47085,                                  -- Vortex Pinnacle
 44541,44711,44712,44840,45124,                      -- Lost City
 40030,40040,40228,40355,40365,44314,48798,48801,    -- Grim Batol, including Valiona
 48975,48976,49039,49040,49041,49042,49481,51594,57866); -- Deadmines
