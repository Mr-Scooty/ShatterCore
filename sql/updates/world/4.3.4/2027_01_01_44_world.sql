-- Dragon Soul heroic, before Power of the Aspects. The instance applies
-- the optional April reduction. Do not compound the later 30% reduction
-- present on some imported templates. Use absolute values for replays.
-- Sources and approximation notes in doc/DragonSoulHeroic.md.

-- Warlord Zon'ozz, Claw, Eye and Flail of Go'rath. The heroic phase
-- keeps its adds alive until killed. These have distinct health pools.
UPDATE `creature_template` SET `HealthModifier`=1007 WHERE `entry`=55310;
UPDATE `creature_template` SET `HealthModifier`=3021 WHERE `entry`=55311;
UPDATE `creature_template` SET `HealthModifier`=23 WHERE `entry`=55758;
UPDATE `creature_template` SET `HealthModifier`=30 WHERE `entry`=55759;
UPDATE `creature_template` SET `HealthModifier`=9.2 WHERE `entry`=55752;
UPDATE `creature_template` SET `HealthModifier`=14 WHERE `entry`=55753;
UPDATE `creature_template` SET `HealthModifier`=4 WHERE `entry`=55755;
UPDATE `creature_template` SET `HealthModifier`=5.2 WHERE `entry`=55756;

-- Yor'sahj. The six globules and the Mana Void already have full health.
UPDATE `creature_template` SET `HealthModifier`=1042 WHERE `entry`=55314;
UPDATE `creature_template` SET `HealthModifier`=2700 WHERE `entry`=55315;

-- Hagara, Frozen Binding Crystal and Bound Lightning Elemental.
-- The corresponding 25-player values are already unreduced.
UPDATE `creature_template` SET `HealthModifier`=600 WHERE `entry`=57955;
UPDATE `creature_template` SET `HealthModifier`=30 WHERE `entry`=57832;
UPDATE `creature_template` SET `HealthModifier`=20 WHERE `entry`=58250;

-- Ultraxion
UPDATE `creature_template` SET `HealthModifier`=990 WHERE `entry`=56577;
UPDATE `creature_template` SET `HealthModifier`=3217 WHERE `entry`=56578;

-- Blackhorn and Goriona. The boarding party had roughly one tenth
-- of its intended health. The two types of elite have equal budgets.
UPDATE `creature_template` SET `HealthModifier`=435 WHERE `entry`=57847;
UPDATE `creature_template` SET `HealthModifier`=1044 WHERE `entry`=57848;
UPDATE `creature_template` SET `HealthModifier`=310 WHERE `entry`=57938;
UPDATE `creature_template` SET `HealthModifier`=930 WHERE `entry`=57939;
UPDATE `creature_template` SET `HealthModifier`=19 WHERE `entry` IN (57837,57839);
UPDATE `creature_template` SET `HealthModifier`=60 WHERE `entry` IN (57838,57840);
UPDATE `creature_template` SET `HealthModifier`=50 WHERE `entry` IN (57841,57843);
UPDATE `creature_template` SET `HealthModifier`=170 WHERE `entry` IN (57842,57844);
UPDATE `creature_template` SET `HealthModifier`=6 WHERE `entry`=57717;
UPDATE `creature_template` SET `HealthModifier`=21 WHERE `entry`=57718;

-- Spine. Retain the separate 15% heroic Burning Tendon hotfix.
UPDATE `creature_template` SET `HealthModifier`=9.33 WHERE `entry` IN (57880,57902,57905);
UPDATE `creature_template` SET `HealthModifier`=28.92 WHERE `entry` IN (57881,57903,57906);
UPDATE `creature_template` SET `HealthModifier`=114.75 WHERE `entry`=56517;
UPDATE `creature_template` SET `HealthModifier`=355.73 WHERE `entry`=56518;
UPDATE `creature_template` SET `HealthModifier`=3.5 WHERE `entry`=57896;
UPDATE `creature_template` SET `HealthModifier`=10.85 WHERE `entry`=57897;
UPDATE `creature_template` SET `HealthModifier`=125.46 WHERE `entry` IN (57885,57888);
UPDATE `creature_template` SET `HealthModifier`=388.874 WHERE `entry` IN (57886,57889);

-- Madness. Keep the shared body and head pools equal. The Parasite
-- and Congealing Blood use heroic-only templates with a 25-player fork.
UPDATE `creature_template` SET `HealthModifier`=1778 WHERE `entry` IN (58000,58125);
UPDATE `creature_template` SET `HealthModifier`=5335 WHERE `entry` IN (58001,58126);
UPDATE `creature_template` SET `HealthModifier`=468 WHERE `entry` IN (58129,58131,58133);
UPDATE `creature_template` SET `HealthModifier`=1404 WHERE `entry` IN (58130,58132,58134);
UPDATE `creature_template` SET `HealthModifier`=210 WHERE `entry`=58137;
UPDATE `creature_template` SET `HealthModifier`=600 WHERE `entry`=58138;
UPDATE `creature_template` SET `HealthModifier`=3 WHERE `entry`=58142;
UPDATE `creature_template` SET `HealthModifier`=9 WHERE `entry`=58143;
UPDATE `creature_template` SET `HealthModifier`=12 WHERE `entry` IN (58144,57798);
UPDATE `creature_template` SET `HealthModifier`=36 WHERE `entry`=58145;
UPDATE `creature_template` SET `HealthModifier`=16 WHERE `entry`=58135;
UPDATE `creature_template` SET `HealthModifier`=52 WHERE `entry`=58136;
UPDATE `creature_template` SET `HealthModifier`=38 WHERE `entry`=57479;
UPDATE `creature_template` SET `HealthModifier`=114 WHERE `entry`=58034;
UPDATE `creature_template` SET `HealthModifier`=21 WHERE `entry` IN (58140,58141);
UPDATE `creature_template` SET `HealthModifier`=41 WHERE `entry`=58127;
UPDATE `creature_template` SET `HealthModifier`=125 WHERE `entry`=58128;
UPDATE `creature_template` SET `HealthModifier`=40 WHERE `entry`=57980;
