-- On normal, the body must die from direct or shared damage to the exposed
-- head. Keep both vehicle heads protected. Onyxia's AI allows death once
-- Nefarian lands, but the static flag otherwise caps damage at one health.
UPDATE `creature_template` SET `StaticFlags`=`StaticFlags` & ~0x00000008
WHERE `entry` IN (41570,51101,41270,51116);
