-- Grim Batol. These heroic spawns still used the level of their normal entry.
-- Cover both seer and armsmaster paths and both types of Umbriss reinforcement.
UPDATE `creature_template` SET `minlevel` = 85, `maxlevel` = 85
WHERE `minlevel` = 84 AND `maxlevel` = 84 AND `entry` IN (
    48348,48350,48509, -- Trogg Dwellers, Malignant Trogg
    48595,48597,48610,48611,48666, -- Twilight Earthshaper, Stormbreaker, Armsmasters, Enforcer
    48654,48661,48745,48746); -- Crimsonborne and Azureborne Guardians, Azureborne Seers
