-- Start Power Word: Barrier when the summoned unit is in the world.
-- The creation event runs too early for its linked aura cast.
UPDATE `smart_scripts` SET `event_type` = 54
WHERE `entryorguid` = 33248 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 63
  AND `action_type` = 11 AND `action_param1` = 40031;

-- Spirit Link Totem casts its damage reduction aura on summon.
UPDATE `creature_template` SET `spell1` = 98007 WHERE `entry` = 53006 AND `spell1` = 0;
