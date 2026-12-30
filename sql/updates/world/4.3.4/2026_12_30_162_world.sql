-- Missing heroic melee data. Keep normal-mode numbers, spell damage and the
-- caster-only adds untouched. Use the same melee profiles as the other bosses,
-- Naz'jar trash and small packs in the instance. Erunak swings two axes.
UPDATE `creature_template` SET `BaseVariance` = 0.5, `DamageModifier` = CASE `entry`
    WHEN 49072 THEN 60   -- Erunak Stonespeaker
    WHEN 49082 THEN 120  -- Mindbender Ghur'sha
    WHEN 49102 THEN 55   -- Tainted Sentry
    WHEN 49078 THEN 8    -- Gilgoblin Hunter
    WHEN 49304 THEN 55   -- Void Seeker (Halls of Origination, not Setesh's summon)
END WHERE `entry` IN (49072,49082,49102,49078,49304) AND `DamageModifier` = 1;

-- Stonecore Flayer's heroic template still has the normal level.
UPDATE `creature_template` SET `minlevel` = 85, `maxlevel` = 85
WHERE `entry` = 49663 AND `minlevel` = 82 AND `maxlevel` = 82;

-- The loader uses only the difficulty template's addon. Preserve the same
-- ambient visuals as the base entries where no spawn addon overrides them.
UPDATE `creature_template_addon` SET `auras` = '77783' WHERE `entry` = 40016 AND COALESCE(`auras`, '') = ''; -- Runty
UPDATE `creature_template_addon` SET `auras` = '85654' WHERE `entry` = 49624 AND COALESCE(`auras`, '') = ''; -- Azil
UPDATE `creature_template_addon` SET `auras` = '83665' WHERE `entry` = 49061 AND COALESCE(`auras`, '') = ''; -- Blight Beast
