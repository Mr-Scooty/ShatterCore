-- Unit::DealDamage applies CREATURE_STATIC_FLAG_UNKILLABLE after DamageTaken.
-- On normal, Glubtok's overload and Helix's Oafguard handle their own death
-- delays. Foe Reaper's immunity ends when the four machines power him up.
UPDATE `creature_template` SET `StaticFlags`=`StaticFlags` & ~0x00000008
WHERE `entry` IN (47162,47296,43778);
